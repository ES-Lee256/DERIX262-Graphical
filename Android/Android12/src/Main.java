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

import static net.esriclee.derix.Player.*;
public class Main extends Activity {
 static final int BG=0xff121416,CARD=0xff1c2023,SOFT=0xff282d30,MINT=0xff98ddc9,
    WHITE=0xfff0f1f2,MUTE=0xffa7b0b5,GOLD=0xffffc384;
 static final int OPEN=41,ADD=42,IMPORT=43,SAVE=44,TREE=45,FOLDER=46;
 static final String URL="https://github.com/PalMusicFan/DERIX262";
 boolean closed,tracking;
 TextView title,subtitle,clock,end,speed,queue,mainButton,folder;
 ListView entries;
 BaseAdapter adapter;
 int lastRevision=-1,lastCurrent=-2;
 SeekBar seek;
 Dialog mix;
 TextView[] strips=new TextView[11];
 ArrayList<String> waiting;
 Uri waitingList;
 int dp(float a){return Math.round(a*getResources().getDisplayMetrics().density);}
 void toast(String s){Toast.makeText(this,s,Toast.LENGTH_SHORT).show();}
 LinearLayout row(boolean vertical){
    LinearLayout a=new LinearLayout(this);a.setOrientation(vertical?1:0);
    a.setGravity(Gravity.CENTER_VERTICAL);return a;
 }
 void pad(View v,int x,int y){v.setPadding(dp(x),dp(y),dp(x),dp(y));}
 GradientDrawable shape(int color,int radius){
    GradientDrawable d=new GradientDrawable();d.setColor(color);d.setCornerRadius(dp(radius));return d;
 }
 void add(LinearLayout p,View v,int w,int h,float weight){
    p.addView(v,new LinearLayout.LayoutParams(w>0?dp(w):w,h>0?dp(h):h,weight));
 }
 TextView label(String s,int size,int color,boolean bold){
    TextView v=new TextView(this);v.setText(s);v.setTextSize(size);v.setTextColor(color);
    v.setGravity(Gravity.CENTER_VERTICAL);
    if(bold)v.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
    return v;
 }
 TextView action(String s,int color,View.OnClickListener l){
    TextView t=label(s,15,color==MINT?BG:WHITE,true);t.setGravity(Gravity.CENTER);
    t.setBackground(new RippleDrawable(ColorStateList.valueOf(0x4488ccbb),shape(color,12),null));
    t.setOnClickListener(l);t.setFocusable(true);t.setMaxLines(1);return t;
 }
 void gap(LinearLayout p,int w,int h){add(p,new View(this),w,h,0);}
 void single(TextView t){t.setSingleLine(true);t.setEllipsize(android.text.TextUtils.TruncateAt.MIDDLE);}

 TextView control(String glyph,String desc,View.OnClickListener fn){
   TextView v=action(glyph,BG,fn);v.setTextSize(26);v.setContentDescription(desc);v.setTypeface(Typeface.DEFAULT);return v;
 }
 void build(){
   boolean compact=getResources().getConfiguration().screenHeightDp<480;
   LinearLayout root=row(true);root.setGravity(Gravity.TOP);root.setBackgroundColor(BG);pad(root,16,compact?0:8);
   LinearLayout bar=row(false);
   TextView brand=label("DERIX",19,WHITE,true);brand.setLetterSpacing(.08f);
   add(bar,brand,0,48,1);
   speed=action("",SOFT,v->tempo());add(bar,speed,88,40,0);
   gap(bar,6,1);TextView menu=control("⋮",tr("More","更多"),this::more);add(bar,menu,48,48,0);
   add(root,bar,-1,48,0);
   title=label("",compact?17:22,WHITE,true);single(title);add(root,title,-1,compact?28:42,0);
   subtitle=label("",13,MUTE,false);single(subtitle);if(!compact)add(root,subtitle,-1,24,0);
   LinearLayout timeline=row(false);
   clock=label("",12,MUTE,false);end=label("",12,MUTE,false);end.setGravity(Gravity.END|Gravity.CENTER_VERTICAL);
   add(timeline,clock,54,36,0);
   seek=new SeekBar(this);seek.setProgressTintList(ColorStateList.valueOf(MINT));
   seek.setThumbTintList(ColorStateList.valueOf(MINT));seek.setMax(10000);
   seek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
     public void onProgressChanged(SeekBar s,int p,boolean user){
       if(user){int pos=(int)(total*(long)p/10000);clock.setText(time(pos));if(!tracking)jump(pos);}
     }
     public void onStartTrackingTouch(SeekBar s){tracking=true;}
     public void onStopTrackingTouch(SeekBar s){tracking=false;jump((int)(total*(long)s.getProgress()/10000));}
   });
   add(timeline,seek,0,42,1);add(timeline,end,54,36,0);add(root,timeline,-1,compact?38:46,0);
   LinearLayout buttons=row(false);
   add(buttons,control("◁",tr("Previous","上一首"),v->step(-1)),0,48,1);
   mainButton=control("▶",tr("Play","播放"),v->{if(songs.isEmpty())pick(FOLDER);else toggle();});
   mainButton.setTextColor(MINT);add(buttons,mainButton,0,48,1);
   add(buttons,control("▷",tr("Next","下一首"),v->step(1)),0,48,1);
   add(buttons,control("↻",tr("Restart","重播"),v->restart()),0,48,1);
   add(buttons,control("■",tr("Stop","停止"),v->stopSong()),0,48,1);
   add(root,buttons,-1,compact?48:58,0);
   View divider=new View(this);divider.setBackgroundColor(SOFT);add(root,divider,-1,1,0);
   LinearLayout head=row(false);queue=label("",16,WHITE,true);single(queue);add(head,queue,0,46,1);
   TextView choose=action(tr("Select folder","选择文件夹"),SOFT,v->pick(FOLDER));
   add(head,choose,132,44,0);add(root,head,-1,compact?48:60,0);
   folder=label("",12,MUTE,false);folder.setSingleLine(true);folder.setEllipsize(android.text.TextUtils.TruncateAt.START);
   add(root,folder,-1,compact?20:28,0);
   entries=new ListView(this);entries.setDivider(null);entries.setDividerHeight(0);
   adapter=new BaseAdapter(){
     public int getCount(){return songs.size();}
     public Object getItem(int i){return songs.get(i);}
     public long getItemId(int i){return i;}
     public View getView(int i,View recycled,ViewGroup parent){
       LinearLayout r=(LinearLayout)recycled;
       if(r==null){
         r=row(false);pad(r,8,2);
         add(r,label("",13,MUTE,false),46,48,0);
         TextView t=label("",16,WHITE,false);single(t);add(r,t,0,48,1);
         TextView del=control("×","",null);del.setTextSize(21);del.setTextColor(MUTE);add(r,del,46,48,0);
       }
       Song item=songs.get(i);
       r.setBackground(shape(i==current?CARD:BG,10));
       ((TextView)r.getChildAt(0)).setText(i==current?"♫":Integer.toString(i+1));
       TextView name=(TextView)r.getChildAt(1);name.setText(item.name);name.setTextColor(i==current?MINT:WHITE);
       r.setOnClickListener(v->select(i,1));r.getChildAt(2).setOnClickListener(v->remove(i));
       r.getChildAt(2).setContentDescription(tr("Remove ","移除 ")+item.name);
       return r;
     }
   };
   entries.setAdapter(adapter);add(root,entries,-1,0,1);setContentView(root);lastRevision=-1;update();
 }
 void list(){revision++;update();}
 String time(int tick){long sec=ms(tick)/1000;return String.format(Locale.US,"%02d:%02d",sec/60,sec%60);}
 void update(){
    title.setText(current<0?tr("Choose a music folder","请选择音乐文件夹"):songs.get(current).name);
    subtitle.setText((songs.size()>1?tr("Loop all","顺序循环"):tr("Repeat one","单曲循环"))+"   ·   OPL3 Surround");
    if(!tracking){clock.setText(time(at));seek.setProgress((int)(10000L*at/Math.max(total,1)));}
    seek.setEnabled(total>0);end.setText(time(total));
    mainButton.setText(wantPlay?"❚❚":"▶");mainButton.setContentDescription(wantPlay?tr("Pause","暂停"):tr("Play","播放"));
    speed.setText(String.format(Locale.US,"%.1f%%",1700000.0/div));
    queue.setText(tr("Queue","播放列表")+"  "+songs.size());
    String path=saved();
    if(!path.isEmpty())try{path=DocumentsContract.getTreeDocumentId(Uri.parse(path));}catch(Exception ignored){}
    folder.setText(scanning?tr("Scanning folders…","正在扫描文件夹…"):path.isEmpty()?tr("Select a folder to scan RIX music","选择文件夹以扫描 RIX 乐曲"):path);
    if(lastRevision!=revision){
       adapter.notifyDataSetChanged();lastRevision=revision;
       if(current>=0&&lastCurrent!=current&&(current<entries.getFirstVisiblePosition()||current>entries.getLastVisiblePosition()))entries.setSelection(current);
       lastCurrent=current;
    }
    if(mix!=null&&mix.isShowing())meters();
 }
 void more(View anchor){
    PopupMenu p=new PopupMenu(this,anchor);
    String[] opts={tr("Channel mixer","分轨控制"),tr("Open files","打开文件"),tr("Add files","添加文件"),
      tr("Refresh folder","刷新文件夹"),tr("Import LST","导入 LST"),tr("Export LST","导出 LST"),
      tr("简体中文","English"),tr("Help","帮助"),tr("About","关于")};
    for(int i=0;i<opts.length;i++)p.getMenu().add(0,i+1,i,opts[i]);
    p.setOnMenuItemClickListener(it->{switch(it.getItemId()){
     case 1:mixer();break;case 2:pick(OPEN);break;case 3:pick(ADD);break;
     case 4:if(saved().isEmpty())pick(FOLDER);else scan(Uri.parse(saved()),false);break;
     case 5:pick(IMPORT);break;case 6:pick(SAVE);break;
     case 7:cn=!cn;cache.edit().putBoolean("cn",cn).apply();build();sync();break;
     case 8:help();break;case 9:about();break;
    }return true;});p.show();
 }
 void about(){
    LinearLayout b=row(true);pad(b,22,10);
    add(b,label(tr("Based on the open-source DERIX262 project on GitHub.","本项目基于 GitHub 上的开源项目 DERIX262 构建。"),15,WHITE,false),-1,-2,0);
    TextView link=label(URL,14,MINT,true);link.setPaintFlags(link.getPaintFlags()|Paint.UNDERLINE_TEXT_FLAG);
    link.setOnClickListener(v->{try{startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(URL)));}catch(Exception e){toast(URL);}});
    pad(link,0,12);add(b,link,-1,-2,0);
    add(b,label(tr("Author: Esric Lee\nCreated: December 17, 2026","作者：Esric Lee\n制作日期：2026年12月17日")+"\n\nAndroid ARM64  ·  1.0\nSDLPAL / BSPAL / AdPlug\nNuked OPL3 · Nuke.YKT (LGPL 2.1+)\nDERIX · GPL 3.0+\n"+tr("Audio underruns: ","音频缓冲欠载次数：")+underruns,14,MUTE,false),-1,-2,0);
    new AlertDialog.Builder(this).setTitle(tr("About DERIX","关于 DERIX")).setView(b).setPositiveButton(android.R.string.ok,null).show();
 }
 void help(){new AlertDialog.Builder(this).setTitle(tr("Help","帮助")).setMessage(tr(
 "Select a folder to include RIX files in subfolders. The folder reopens on launch. Tap a track to play. Drag the timeline to seek. Tap the percentage to change tempo. Open ⋮ → Channel mixer to mute individual voices.\n\nLST files contain one filename or path per line. Choose the music folder if prompted.\n\nKeyboard: Space/K, P/C, S, Home, ←/→, 1–9, 0, minus, Backspace, keypad +/−, Ctrl+0, Ctrl+O/A/L/S, Esc.",
 "选择文件夹会扫描其下所有 RIX 文件，并记住目录。点曲名播放，拖动进度条定位。点百分比调速。在右上角 ⋮ → 分轨控制 中切换各声道。\n\nLST 每行一个文件名或路径。若出现提示，请选择曲目所在目录。\n\n外接键盘：空格/K 播放暂停，P/C 暂停继续，S 停止，Home 重播，左右切歌。主键盘 1–9、0、减号控制分轨，退格全开，小键盘加减调速。Ctrl+0 原速，Ctrl+O/A/L/S 打开、追加、导入、导出。Esc 退出。")).setPositiveButton(android.R.string.ok,null).show();}
 void tempo(){
    LinearLayout b=row(false);pad(b,18,16);
    TextView speedNow=action("",SOFT,v->{div=17000;update();((TextView)v).setText("100%");});
    add(b,action("−",SOFT,v->{div=Math.min(65500,div+500);speedNow.setText(String.format(Locale.US,"%.1f%%",1700000.0/div));}),54,52,0);
    speedNow.setText(speed.getText());add(b,speedNow,0,52,1);
    add(b,action("+",SOFT,v->{div=Math.max(8500,div-500);speedNow.setText(String.format(Locale.US,"%.1f%%",1700000.0/div));}),54,52,0);
    new AlertDialog.Builder(this).setTitle(tr("Tempo · tap % to reset","速度 · 点击百分比恢复原速")).setView(b).setPositiveButton(android.R.string.ok,null).show();
 }
 void mixer(){
    LinearLayout col=row(true);pad(col,18,10);ScrollView sv=new ScrollView(this);sv.addView(col);
    for(int k=0;k<11;k++){
       int bit=1<<k;strips[k]=action("",SOFT,v->{mask^=bit;meters();});add(col,strips[k],-1,48,0);gap(col,1,5);
    }
    meters();
    mix=new AlertDialog.Builder(this).setTitle(tr("Channel mixer","分轨控制")).setView(sv)
        .setNeutralButton(tr("All on","全部开启"),null).setPositiveButton(tr("Done","完成"),null).create();
    mix.show();((AlertDialog)mix).getButton(-3).setOnClickListener(v->{mask=2047;meters();});
 }
 void meters(){
   synchronized(lock){
    for(int k=0;k<11;k++){
       boolean on=(mask&(1<<k))!=0,active=total>0&&(k<9||status[1]!=0);
       int vol=status[k+2];
       TextView t=strips[k];t.setTextColor(on?MINT:GOLD);
       String bars="";for(int n=0;n<8;n++)bars+=active&&on&&n*127<8*vol?"▰":"▱";
       t.setText(String.format(Locale.US,"%s %02d    %s   %s   %s",tr("Ch","声道"),k+1,bars,active?(""+vol):"—",on?tr("On","开"):tr("Muted","静音")));
    }
   }
 }

 String name(Uri uri){
    try(Cursor c=getContentResolver().query(uri,new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)){
       if(c!=null&&c.moveToFirst())return c.getString(0);
    }catch(Exception ignored){}
    return uri.getLastPathSegment();
 }
 void grant(Uri u){try{getContentResolver().takePersistableUriPermission(u,Intent.FLAG_GRANT_READ_URI_PERMISSION);}catch(Exception ignored){}}
 Song get(Uri u){
    try{
       byte[] data=read(u,32767);if(data.length<16||data[0]!=(byte)170||data[1]!=85)return null;
       String n=name(u);if(n==null)return null;
       cache.edit().putString(n,u.toString()).apply();return new Song(u,n,n);
    }catch(Exception e){return null;}
 }
 void pick(int op){
   if(op==SAVE&&songs.isEmpty()){toast(tr("Add music first","请先添加乐曲"));return;}
   Intent intent=new Intent(op==SAVE?Intent.ACTION_CREATE_DOCUMENT:(op==TREE||op==FOLDER)?Intent.ACTION_OPEN_DOCUMENT_TREE:Intent.ACTION_OPEN_DOCUMENT);
    if(op==FOLDER&&!saved().isEmpty()){
       Uri tree=Uri.parse(saved());
       intent.putExtra(DocumentsContract.EXTRA_INITIAL_URI,DocumentsContract.buildDocumentUriUsingTree(tree,DocumentsContract.getTreeDocumentId(tree)));
    }
   if(op==FOLDER||op==TREE)intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION|Intent.FLAG_GRANT_PREFIX_URI_PERMISSION);
   if(op!=TREE&&op!=FOLDER){intent.setType(op==SAVE?"application/octet-stream":"*/*").addCategory(Intent.CATEGORY_OPENABLE);}
   if(op==OPEN||op==ADD)intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true);
   if(op==SAVE)intent.putExtra(Intent.EXTRA_TITLE,"DERIX.lst");
   try{startActivityForResult(intent,op);}catch(Exception e){toast(tr("No system document picker","系统缺少文件选择器"));}
 }
 void accept(ArrayList<Song> files,boolean append){
    if(files.isEmpty()){toast(tr("No playable RIX files","未找到可播放的 RIX 文件"));return;}
    int old=append?songs.size():0;
    scanId++;scanning=false;
    if(!append){clearTrack();songs.clear();}
    songs.addAll(files);
    if(old==0||current<0)select(0,1);else{list();update();}
 }
 String leaf(String s){return s.substring(s.lastIndexOf('/')+1);}
 Uri child(Uri root,String rel){
    try{
      String id=DocumentsContract.getTreeDocumentId(root);
      for(String part:rel.split("/")){
        if(part.isEmpty()||part.equals("."))continue;
        Uri children=DocumentsContract.buildChildDocumentsUriUsingTree(root,id);String found=null;
        try(Cursor c=getContentResolver().query(children,new String[]{DocumentsContract.Document.COLUMN_DOCUMENT_ID,DocumentsContract.Document.COLUMN_DISPLAY_NAME},null,null,null)){
          while(c!=null&&c.moveToNext())if(part.equalsIgnoreCase(c.getString(1))){found=c.getString(0);break;}
        }
        if(found==null)return null;id=found;
      }
      return DocumentsContract.buildDocumentUriUsingTree(root,id);
    }catch(Exception ignored){return null;}
 }
 void importList(Uri tree){
    final ArrayList<String> lines=waiting;final Uri listUri=waitingList;
    if(lines==null)return;
    new Thread(()->{
      ArrayList<Song> q=new ArrayList<>();
      for(String raw:lines){
        String path=raw.replace('\\','/');String file=leaf(path);Song song=null;
        try{
          if(path.startsWith("content://"))song=get(Uri.parse(path));
          if(song==null&&tree!=null){
             Uri u=child(tree,path);if(u==null)u=child(tree,file);if(u!=null)song=get(u);
          }
          if(song==null&&tree==null){
             String id=DocumentsContract.getDocumentId(listUri);
             String rel=id.substring(0,id.lastIndexOf('/')+1)+path;
             song=get(DocumentsContract.buildDocumentUri(listUri.getAuthority(),rel));
          }
        }catch(Exception ignored){}
        if(song==null&&tree==null&&!path.contains("/")){
           String v=cache.getString(file,null);if(v!=null)song=get(Uri.parse(v));
        }
        if(song!=null)q.add(song);
      }
      ui.post(()->{
         if(closed||lines!=waiting)return;
         if(tree==null&&q.size()<lines.size()){
           new AlertDialog.Builder(this).setTitle(tr("Locate music","定位乐曲")).setMessage(tr("Choose the folder containing the RIX files referenced by this playlist.","请选择此列表引用的 RIX 文件所在目录。"))
           .setPositiveButton(tr("Choose folder","选择文件夹"),(d,i)->pick(TREE)).setNegativeButton(android.R.string.cancel,null).show();
         }else{accept(q,false);if(!q.isEmpty()&&q.size()<lines.size())toast(tr("Unavailable tracks skipped: ","跳过无法读取的曲目：")+(lines.size()-q.size()));}
      });
    }).start();
 }
 protected void onActivityResult(int op,int result,Intent data){
   super.onActivityResult(op,result,data);if(result!=RESULT_OK||data==null)return;
   Uri u=data.getData();
   try{
     if(op==SAVE){
       HashSet<String> names=new HashSet<>();boolean duplicate=false;
       for(Song s:songs)if(!names.add(s.name))duplicate=true;
       try(Writer w=new OutputStreamWriter(getContentResolver().openOutputStream(u,"wt"),StandardCharsets.UTF_8)){
        for(Song s:songs)w.write((duplicate?s.uri.toString():s.name)+"\r\n");
       }
       toast(tr("Playlist saved","列表已保存"));return;
     }
     if(op==FOLDER){
       if(u==null)return;
       try{
          getContentResolver().takePersistableUriPermission(u,Intent.FLAG_GRANT_READ_URI_PERMISSION);
          if(!cache.edit().putString("tree",u.toString()).commit())throw new IOException();
       }catch(Exception ex){toast(tr("Cannot retain access. Choose a local folder.","无法保留访问权限，请改选本机文件夹。"));return;}
       scan(u,false);return;
     }
     if(op==TREE){grant(u);importList(u);return;}
     if(op==IMPORT){
        byte[] b=read(u,524288);String content;
        try{content=StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(b)).toString();}
        catch(CharacterCodingException e){content=new String(b,"GBK");}
        waitingList=u;waiting=new ArrayList<>();
        for(String l:content.replace("\ufeff","").split("\n"))if(!l.trim().isEmpty())waiting.add(l.trim());
        if(waiting.isEmpty())throw new IOException();
        importList(null);return;
     }
     ClipData clips=data.getClipData();int size=clips==null?1:clips.getItemCount();
     
     ArrayList<Uri> uris=new ArrayList<>();
     for(int i=0;i<size;i++){Uri x=clips==null?u:clips.getItemAt(i).getUri();grant(x);uris.add(x);}
     new Thread(()->{ArrayList<Song> files=new ArrayList<>();for(Uri x:uris){Song s=get(x);if(s!=null)files.add(s);}
       ui.post(()->{if(!closed)accept(files,op==ADD);});}).start();
   }catch(Exception ex){toast(tr("Check the file and folder access.","请检查文件及目录权限。"));}
 }
 @Override public boolean dispatchKeyEvent(KeyEvent e){
    int key=e.getKeyCode();
    if(e.getAction()==KeyEvent.ACTION_DOWN &&
       (key==KeyEvent.KEYCODE_DPAD_LEFT||key==KeyEvent.KEYCODE_DPAD_RIGHT||
        key==KeyEvent.KEYCODE_SPACE||key==KeyEvent.KEYCODE_MOVE_HOME)){
       if(e.getRepeatCount()==0)onKeyDown(key,e);
       return true;
    }
    return super.dispatchKeyEvent(e);
 }
 public boolean onKeyDown(int key,KeyEvent e){
    if(e.isCtrlPressed()){
      switch(key){case 43:pick(OPEN);break;case 29:pick(ADD);break;case 40:pick(IMPORT);break;case 47:pick(SAVE);break;case 7:div=17000;break;default:return super.onKeyDown(key,e);}
    }else if(key>=8&&key<=16)mask^=1<<(key-8);
    else switch(key){
     case 7:mask^=512;break;case 69:mask^=1024;break;case 67:mask=2047;break;
     case 81:case 157:div=Math.max(8500,div-50);break;case 156:div=Math.min(65500,div+50);break;
     case 62:case 39:case 85:toggle();break;case 44:case 127:pause(true);break;case 31:case 126:pause(false);break;
     case 47:case 86:stopSong();break;case 122:restart();break;case 21:case 88:step(-1);break;case 22:case 87:step(1);break;
     case 111:stopSong();finish();break;case 131:help();break;case 112:if(current>=0)remove(current);break;
     default:return super.onKeyDown(key,e);
    }
    update();return true;
 }

 final Runnable refresh=new Runnable(){public void run(){if(!closed){update();ui.postDelayed(this,200);}}};
 protected void onCreate(Bundle b){
    super.onCreate(b);getWindow().setStatusBarColor(BG);getWindow().setNavigationBarColor(BG);
    setVolumeControlStream(AudioManager.STREAM_MUSIC);
    build();listChanged=notifyQueue;restore();
 }
 final Runnable notifyQueue=()->{if(!closed)adapter.notifyDataSetChanged();};
 protected void onStart(){super.onStart();ui.post(refresh);}
 protected void onStop(){ui.removeCallbacks(refresh);super.onStop();}
 public void onConfigurationChanged(android.content.res.Configuration c){super.onConfigurationChanged(c);build();}
 protected void onDestroy(){
    if(listChanged==notifyQueue)listChanged=null;
    if(isFinishing()&&PlaybackService.live==null&&!wantPlay){
      scanId++;scanning=false;clearTrack();songs.clear();
    }
    closed=true;ui.removeCallbacks(refresh);if(mix!=null)mix.dismiss();super.onDestroy();
 }
}
