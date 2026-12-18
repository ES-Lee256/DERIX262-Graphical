// SPDX-License-Identifier: GPL-3.0-or-later
package net.esriclee.derix;

import android.app.*;
import android.content.*;
import android.media.*;
import android.media.session.*;
import android.os.*;
import static net.esriclee.derix.Player.*;

public final class PlaybackService extends Service {
 static PlaybackService live;
 private MediaSession session;
 private AudioManager audioManager;
 private AudioFocusRequest focus;
 private boolean focused,foreground;
 private String last="",previous="";
 private PowerManager.WakeLock cpu;
 private static final String CHANNEL="now_playing";
 private final BroadcastReceiver unplugged=new BroadcastReceiver(){
    public void onReceive(Context c,Intent i){pause(true);}
 };
 private final Runnable pulse=new Runnable(){
   public void run(){if(live==PlaybackService.this){publish();ui.postDelayed(this,750);}}
 };
 public IBinder onBind(Intent i){return null;}
 @Override public void onCreate(){
   super.onCreate();live=this;
   cpu=getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK,"DERIX:Music");
   cpu.setReferenceCounted(false);
   NotificationManager nm=getSystemService(NotificationManager.class);
   NotificationChannel ch=new NotificationChannel(CHANNEL,"DERIX",NotificationManager.IMPORTANCE_LOW);
   ch.setSound(null,null);ch.setShowBadge(false);nm.createNotificationChannel(ch);
   session=new MediaSession(this,"DERIX");
   session.setSessionActivity(openApp());
   session.setCallback(new MediaSession.Callback(){
     public void onPlay(){pause(false);}
     public void onPause(){pause(true);}
     public void onSkipToNext(){step(1);}
     public void onSkipToPrevious(){step(-1);}
     public void onStop(){stopSong();}
     public void onSeekTo(long millis){
       if(total>0)jump((int)Math.round(Math.max(0,Math.min(millis,ms(total)))*1193182.0/17000000.0));
     }
   });
   audioManager=getSystemService(AudioManager.class);
   focus=new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
     .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
     .setOnAudioFocusChangeListener(change->{if(change<0 && live==this){focused=false;pause(true);}}).build();
   registerReceiver(unplugged,new IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY));
   ui.postDelayed(pulse,750);
 }
 private PendingIntent openApp(){
   return PendingIntent.getActivity(this,0,new Intent(this,Main.class).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP),PendingIntent.FLAG_IMMUTABLE);
 }
 private Notification.Action action(int id,int icon,String label){
   Intent intent=new Intent(this,PlaybackService.class).putExtra("cmd",id);
   return new Notification.Action.Builder(icon,label,PendingIntent.getService(this,id,intent,PendingIntent.FLAG_IMMUTABLE)).build();
 }
 @Override public int onStartCommand(Intent i,int flags,int startId){
   int id=i==null?0:i.getIntExtra("cmd",0);
   switch(id){case 1:step(-1);break;case 2:toggle();break;case 3:step(1);break;case 4:stopSong();return START_NOT_STICKY;}
   publish();
   if(current<0)end();
   return START_NOT_STICKY;
 }
 void publish(){
   if(live!=this)return;
   if(current<0&&foreground){end();return;}
   if(wantPlay&&!focused){
     focused=audioManager.requestAudioFocus(focus)==AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
     if(!focused){wantPlay=playing=false;}
   }
   if(!wantPlay&&focused){audioManager.abandonAudioFocusRequest(focus);focused=false;}
   if(wantPlay&&!cpu.isHeld())cpu.acquire();
   if(!wantPlay&&cpu.isHeld())cpu.release();
   String name=current>=0&&current<songs.size()?songs.get(current).name:"DERIX";
   String key=name+"/"+total+"/"+current;
   if(!key.equals(last)){
     session.setMetadata(new MediaMetadata.Builder().putString(MediaMetadata.METADATA_KEY_TITLE,name)
      .putString(MediaMetadata.METADATA_KEY_ARTIST,"DERIX").putLong(MediaMetadata.METADATA_KEY_DURATION,ms(total)).build());
     last=key;
   }
   long actions=PlaybackState.ACTION_PLAY_PAUSE|PlaybackState.ACTION_PLAY|PlaybackState.ACTION_PAUSE|
      PlaybackState.ACTION_STOP|PlaybackState.ACTION_SKIP_TO_NEXT|PlaybackState.ACTION_SKIP_TO_PREVIOUS|PlaybackState.ACTION_SEEK_TO;
   int state=loading?PlaybackState.STATE_BUFFERING:playing?PlaybackState.STATE_PLAYING:PlaybackState.STATE_PAUSED;
   session.setPlaybackState(new PlaybackState.Builder().setActions(actions)
       .setState(state,ms(at),playing?17000f/div:0f,SystemClock.elapsedRealtime()).build());
   if(!session.isActive())session.setActive(true);
   String tag=key+":"+wantPlay+":"+cn;
   if(!tag.equals(previous)||!foreground){
     Notification note=new Notification.Builder(this,CHANNEL)
      .setSmallIcon(android.R.drawable.ic_media_play).setContentTitle(name).setContentText("DERIX")
      .setContentIntent(openApp()).setOnlyAlertOnce(true).setVisibility(Notification.VISIBILITY_PUBLIC)
      .setCategory(Notification.CATEGORY_TRANSPORT).setOngoing(wantPlay).setShowWhen(false)
      .addAction(action(1,android.R.drawable.ic_media_previous,tr("Previous","上一首")))
      .addAction(action(2,wantPlay?android.R.drawable.ic_media_pause:android.R.drawable.ic_media_play,wantPlay?tr("Pause","暂停"):tr("Play","播放")))
      .addAction(action(3,android.R.drawable.ic_media_next,tr("Next","下一首")))
      .addAction(action(4,android.R.drawable.ic_delete,tr("Stop","停止")))
      .setStyle(new Notification.MediaStyle().setMediaSession(session.getSessionToken()).setShowActionsInCompactView(0,1,2)).build();
     if(!foreground){startForeground(17,note);foreground=true;}
     else getSystemService(NotificationManager.class).notify(17,note);
     previous=tag;
   }
 }
 void end(){
   if(live!=this)return;
   session.setActive(false);stopForeground(STOP_FOREGROUND_REMOVE);foreground=false;stopSelf();
 }
 @Override public void onTaskRemoved(Intent root){
    clearTrack();songs.clear();invalidateQueue();scanId++;scanning=false;end();
 }
 @Override public void onDestroy(){
   ui.removeCallbacks(pulse);live=null;session.release();if(cpu.isHeld())cpu.release();
   audioManager.abandonAudioFocusRequest(focus);unregisterReceiver(unplugged);super.onDestroy();
 }
}
