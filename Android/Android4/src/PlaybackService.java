// SPDX-License-Identifier: GPL-3.0-or-later
package net.esriclee.derix;
import android.app.*;
import android.content.*;
import android.media.*;
import android.os.*;
import android.view.KeyEvent;
import static net.esriclee.derix.Player.*;

public final class PlaybackService extends Service {
 static PlaybackService live;
 private AudioManager manager;
 private PowerManager.WakeLock cpu;
 private RemoteControlClient remote;
 private ComponentName component;
 private boolean focused,foreground;
 private String last="";
 private final AudioManager.OnAudioFocusChangeListener focus=change->{if(change<0&&live==this){focused=false;pause(true);}};
 public static class Keys extends BroadcastReceiver{
   @Override public void onReceive(Context c,Intent intent){
     KeyEvent key=intent.getParcelableExtra(Intent.EXTRA_KEY_EVENT);
     if(live==null||key==null||key.getAction()!=KeyEvent.ACTION_DOWN||key.getRepeatCount()!=0)return;
     switch(key.getKeyCode()){
       case 85:case 79:toggle();break;case 126:pause(false);break;case 127:pause(true);break;
       case 86:stopSong();break;case 87:step(1);break;case 88:step(-1);break;
     }
   }
 }
 private final BroadcastReceiver unplugged=new BroadcastReceiver(){
    public void onReceive(Context c,Intent i){pause(true);}
 };
 public IBinder onBind(Intent intent){return null;}
 public void onCreate(){
    super.onCreate();live=this;
    cpu=((PowerManager)getSystemService(POWER_SERVICE)).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK,"DERIX:Music");
    cpu.setReferenceCounted(false);
    manager=(AudioManager)getSystemService(AUDIO_SERVICE);
    component=new ComponentName(this,Keys.class);
    manager.registerMediaButtonEventReceiver(component);
    Intent media=new Intent(Intent.ACTION_MEDIA_BUTTON).setComponent(component);
    remote=new RemoteControlClient(PendingIntent.getBroadcast(this,0,media,0));
    manager.registerRemoteControlClient(remote);
    remote.setTransportControlFlags(RemoteControlClient.FLAG_KEY_MEDIA_PLAY_PAUSE|RemoteControlClient.FLAG_KEY_MEDIA_NEXT|
      RemoteControlClient.FLAG_KEY_MEDIA_PREVIOUS|RemoteControlClient.FLAG_KEY_MEDIA_STOP);
    registerReceiver(unplugged,new IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY));
 }
 public int onStartCommand(Intent intent,int flags,int id){publish();if(current<0)end();return START_NOT_STICKY;}
 void publish(){
    if(live!=this)return;
    if(current<0){end();return;}
    if(wantPlay&&!focused){
      focused=manager.requestAudioFocus(focus,AudioManager.STREAM_MUSIC,AudioManager.AUDIOFOCUS_GAIN)==AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
      if(!focused)wantPlay=playing=false;
    }
    if(!wantPlay&&focused){manager.abandonAudioFocus(focus);focused=false;}
    if(wantPlay&&!cpu.isHeld())cpu.acquire();
    if(!wantPlay&&cpu.isHeld())cpu.release();
    String name=songs.get(current).name;
    remote.setPlaybackState(playing?RemoteControlClient.PLAYSTATE_PLAYING:RemoteControlClient.PLAYSTATE_PAUSED);
    String key=name+":"+total+":"+playing;
    if(key.equals(last)&&foreground)return;
    last=key;
    remote.editMetadata(true).putString(MediaMetadataRetriever.METADATA_KEY_TITLE,name)
      .putString(MediaMetadataRetriever.METADATA_KEY_ARTIST,"DERIX").putLong(MediaMetadataRetriever.METADATA_KEY_DURATION,ms(total)).apply();
    PendingIntent open=PendingIntent.getActivity(this,0,new Intent(this,Main.class).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP),0);
    Notification n=new Notification.Builder(this).setContentTitle(name).setContentText(playing?tr("Playing","播放中"):tr("Paused","已暂停"))
       .setSmallIcon(android.R.drawable.ic_media_play).setOngoing(true).setContentIntent(open).getNotification();
    startForeground(17,n);foreground=true;
 }
 void end(){stopForeground(true);foreground=false;stopSelf();}
 public void onTaskRemoved(Intent root){clearTrack();songs.clear();invalidateQueue();scanId++;scanning=false;end();}
 public void onDestroy(){
   live=null;unregisterReceiver(unplugged);if(cpu.isHeld())cpu.release();
   manager.abandonAudioFocus(focus);manager.unregisterRemoteControlClient(remote);
   manager.unregisterMediaButtonEventReceiver(component);super.onDestroy();
 }
}
