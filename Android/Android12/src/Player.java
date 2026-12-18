// SPDX-License-Identifier: GPL-3.0-or-later
package net.esriclee.derix;
import android.app.*;
import android.os.*;
import android.media.*;
import android.content.*;
import android.content.res.ColorStateList;
import android.provider.*;
import android.database.Cursor;
import android.net.Uri;
import android.graphics.*;
import android.graphics.drawable.*;
import android.view.*;
import android.widget.*;
import java.util.*;
import java.io.*;
import java.nio.*;
import java.nio.charset.*;

import java.util.concurrent.*;
public class Player extends Application {
 static Player app;
 static final ArrayList<Song> songs=new ArrayList<>();
 static final Object lock=new Object();
 static volatile int mask=2047,div=17000,at,total,serial,underruns;
 static volatile boolean playing,dirty;
 static int current=-1,round,revision;
 static volatile int scanId;
 static Runnable listChanged;
 static void invalidateQueue(){revision++;if(listChanged!=null)listChanged.run();}
 static boolean cn,scanning,loading,wantPlay;
 static final int[] status=new int[13];
 static Thread audio;
 static Handler ui;
 static SharedPreferences cache;
 static final ExecutorService reader=Executors.newSingleThreadExecutor();
 static class Song {
   final Uri uri;final String name;final String path;
   Song(Uri u,String n,String p){uri=u;name=n;path=p;}
 }
 static String tr(String en,String zh){return cn?zh:en;}
 static void msg(String en,String zh){Toast.makeText(app,tr(en,zh),Toast.LENGTH_SHORT).show();}
 public void onCreate(){
   super.onCreate();app=this;ui=new Handler(Looper.getMainLooper());
   cache=getSharedPreferences("library",0);cn=cache.getBoolean("cn",false);
 }
 static byte[] read(Uri u,int limit)throws Exception{
   try(InputStream in=app.getContentResolver().openInputStream(u);ByteArrayOutputStream b=new ByteArrayOutputStream()){
     byte[] chunk=new byte[4096];int n;
     while((n=in.read(chunk))!=-1){if(n+b.size()>limit)throw new IOException();b.write(chunk,0,n);}
     return b.toByteArray();
   }
 }
 static long ms(int tick){return Math.round(tick*17000000.0/1193182);}
 static void sync(){
   if(PlaybackService.live!=null)PlaybackService.live.publish();
   else if(playing||wantPlay)app.startForegroundService(new Intent(app,PlaybackService.class));
 }
 static void clearTrack(){
   synchronized(lock){playing=wantPlay=loading=false;dirty=true;serial++;at=total=0;current=-1;lock.notifyAll();}
   invalidateQueue();
 }
 static void select(int i,int direction){choose(i,direction,true);}
 static void choose(int i,int direction,boolean start){
   if(songs.isEmpty())return;
   clearTrack();current=Math.floorMod(i,songs.size());round=0;
   loading=true;wantPlay=start;sync();
   load(current,direction,songs.size(),serial);
 }
 static void load(int index,int direction,int remaining,int token){
   Song item=songs.get(index);
   reader.execute(()->{
     if(token!=serial)return;
     byte[] data=null;
     try{data=read(item.uri,32767);}catch(Exception ignored){}
     final byte[] bytes=data;
     ui.post(()->{
       if(token!=serial)return;
       int n;
       synchronized(lock){
         n=bytes==null?0:Engine.load(bytes,mask);
         if(n>0){
           current=index;total=n;at=0;Arrays.fill(status,127);status[1]=bytes[2];loading=false;
           playing=wantPlay;dirty=true;invalidateQueue();
           if(audio==null){audio=new Thread(Player::playback,"OPL3");audio.start();}
           lock.notifyAll();
         }
       }
       if(n>0){
         cache.edit().putString("lastSong",item.uri.toString()).apply();sync();
       }else if(remaining>1)load(Math.floorMod(index+direction,songs.size()),direction,remaining-1,token);
       else{clearTrack();sync();msg("No playable RIX files","未找到可播放的 RIX 文件");}
     });
   });
 }
 static void step(int delta){if(!songs.isEmpty())select(current+delta,delta);}
 static void remove(int i){
   if(i<0||i>=songs.size())return;
   songs.remove(i);
   if(songs.isEmpty()){clearTrack();sync();}
   else if(i==current||loading)choose(current-(i<current?1:0),1,wantPlay);
   else if(i<current)current--;
   invalidateQueue();
 }
 static void jump(int pos){
   if(total==0)return;
   synchronized(lock){
     serial++;dirty=true;at=Math.max(0,Math.min(pos,total-1));Engine.seek(at,mask);lock.notifyAll();
   }
   sync();
 }
 static void pause(boolean p){
   if(current<0)return;
   synchronized(lock){wantPlay=!p;playing=!p&&!loading;lock.notifyAll();}
   sync();
 }
 static void toggle(){if(current<0)select(0,1);else pause(wantPlay);}
 static void restart(){if(current<0)select(0,1);else{jump(0);round=0;pause(false);}}
 static void stopSong(){pause(true);jump(0);round=0;if(PlaybackService.live!=null)PlaybackService.live.end();}
 static void complete(int id){
   if(id!=serial||current<0||!wantPlay)return;
   if(songs.size()>1)step(1);
   else if(round++<0x388){jump(0);pause(false);}else stopSong();
 }
 static void playback(){
   AudioTrack a=null;
   try{
    android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_AUDIO);
    int sz=Math.max(16384,2*AudioTrack.getMinBufferSize(48000,AudioFormat.CHANNEL_OUT_STEREO,AudioFormat.ENCODING_PCM_16BIT));
    a=new AudioTrack.Builder().setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
       .setAudioFormat(new AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).setSampleRate(48000).build()).setBufferSizeInBytes(sz).build();
    short[] pcm=new short[1920];boolean active=false;long queuedFrames=0;
    while(true){
      synchronized(lock){while(!playing&&!active&&!dirty)lock.wait();}
      int n=0,id;
      synchronized(lock){
        if(dirty){if(active)a.pause();a.flush();queuedFrames=0;active=false;dirty=false;}
        id=serial;
        if(playing){
           if(!active){a.play();active=true;}
           n=Engine.render(pcm,div,mask,status);at=status[0];
           // A zero render means the synth is done, but AudioTrack may still
           // hold the last part of this song. Drain it before flushing.
           if(n==0 && (a.getPlaybackHeadPosition()&0xffffffffL)>=queuedFrames){
             playing=false;ui.post(()->complete(id));
           }
        }else if(active){a.pause();active=false;}
      }
      if(n>0){
        int off=0;while(off<n&&id==serial){int w=a.write(pcm,off,n-off);if(w<=0)throw new IOException();off+=w;}
        queuedFrames+=off/2;
        underruns=a.getUnderrunCount();
      }else Thread.sleep(playing?4:16);
    }
   }catch(Exception ex){ui.post(()->{audio=null;playing=wantPlay=false;msg("Audio output failed","音频输出失败");sync();});}
   finally{if(a!=null)a.release();}
 }

 static String saved(){return cache.getString("tree","");}
 static void restore(){
   if(songs.isEmpty()&&!scanning&&!saved().isEmpty())scan(Uri.parse(saved()),true);
 }
 static void scan(Uri tree,boolean restore){
   final int task=++scanId;scanning=true;
   new Thread(()->{
     ArrayList<Song> found=new ArrayList<>();
     ArrayDeque<String[]> dirs=new ArrayDeque<>();
     HashSet<String> seen=new HashSet<>();
     int failures=0;
     try{
       dirs.add(new String[]{DocumentsContract.getTreeDocumentId(tree),""});
       while(!dirs.isEmpty()){
         String[] dir=dirs.removeFirst();
         if(!seen.add(dir[0]))continue;
         Uri u=DocumentsContract.buildChildDocumentsUriUsingTree(tree,dir[0]);
         String[] cols={"document_id","_display_name","mime_type"};
         try(Cursor c=app.getContentResolver().query(u,cols,null,null,null)){
           if(c==null)throw new IOException();
           while(c.moveToNext()){
             if(task!=scanId)return;
             String id=c.getString(0),name=c.getString(1);
             if(id==null||name==null)continue;
             if(DocumentsContract.Document.MIME_TYPE_DIR.equals(c.getString(2)))dirs.add(new String[]{id,dir[1]+name+"/"});
             else if(name.toLowerCase(Locale.ROOT).endsWith(".rix"))
               found.add(new Song(DocumentsContract.buildDocumentUriUsingTree(tree,id),name,dir[1]+name));
           }
         }catch(Exception ex){failures++;}
       }
     }catch(Exception ex){failures++;}
     found.sort((x,y)->x.path.compareToIgnoreCase(y.path));
     final int skipped=failures;
     ui.post(()->{
       if(task!=scanId)return;
       scanning=false;
       if(skipped>0)msg("Some folders are unavailable. Re-select the folder to grant access.","部分目录无法访问，请重新选择文件夹授权。");
       if(found.isEmpty()){if(skipped==0)msg("No RIX files in this folder","文件夹中没有 RIX 文件");return;}
       HashSet<Uri> existing=new HashSet<>();for(Song s:songs)existing.add(s.uri);
       String last=cache.getString("lastSong","");
       int before=songs.size(),index=0;
       for(Song s:found)if(existing.add(s.uri)){
         if(s.uri.toString().equals(last))index=songs.size();
         songs.add(s);
       }
       invalidateQueue();
       if(current<0)choose(index,1,false);
       if(!restore)Toast.makeText(app,tr("Tracks added: ","已添加曲目：")+(songs.size()-before),Toast.LENGTH_SHORT).show();
     });
   },"RIX-scan").start();
 }
}
