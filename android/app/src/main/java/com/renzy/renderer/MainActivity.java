package com.renzy.renderer;

import android.app.Activity;
import android.os.Bundle;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.view.View;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.SeekBar;
import android.widget.Button;
import java.io.InputStream;
import java.io.ByteArrayOutputStream;

public class MainActivity extends Activity {
    static { System.loadLibrary("renzy_jni"); }
    private static native long create(String obj, String ppm);
    private static native void destroy(long handle);
    private static native void render(long handle, Bitmap bitmap, float yaw, float pitch, float distance, int workers);
    private long handle;
    private Viewer viewer;
    private TextView stats;
    private boolean active;
    private int resolution = 480;
    private int workers = 0;

    private String asset(String name) throws Exception {
        try (InputStream in = getAssets().open(name); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[4096];
            int n;
            while ((n = in.read(buffer)) != -1) out.write(buffer, 0, n);
            return out.toString("UTF-8");
        }
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(0xff0d0f12);
        stats = new TextView(this);
        stats.setTextColor(0xffb8ff5c);
        stats.setPadding(20,20,20,20);
        stats.setText("RENZY / SOFTWARE RENDERER 007");
        root.addView(stats);
        setContentView(root);
        try { handle = create(asset("cube.obj"), asset("checker.ppm")); }
        catch (Exception ex) { stats.setText(ex.toString()); return; }
        viewer = new Viewer();
        root.addView(viewer,new LinearLayout.LayoutParams(-1,0,1));
        TextView label = new TextView(this);
        label.setText("Render width: 480 px · drag to rotate · pinch to zoom");
        root.addView(label);
        SeekBar scale = new SeekBar(this);
        scale.setMax(6); scale.setProgress(2);
        root.addView(scale);
        scale.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onStartTrackingTouch(SeekBar s) {}
            public void onStopTrackingTouch(SeekBar s) {}
            public void onProgressChanged(SeekBar s,int value,boolean user) {
                resolution=240+120*value; label.setText("Render width: "+resolution+" px"); viewer.invalidate();
            }
        });
        Button mode = new Button(this); mode.setText("Workers: Auto"); root.addView(mode);
        mode.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { workers=workers==0?1:workers==1?4:0; mode.setText("Workers: "+(workers==0?"Auto":workers)); }
        });
    }
    @Override protected void onResume(){super.onResume();active=true;if(viewer!=null)viewer.invalidate();}
    @Override protected void onPause(){active=false;super.onPause();}
    @Override protected void onDestroy(){active=false;if(handle!=0){destroy(handle);handle=0;}super.onDestroy();}

    private class Viewer extends View {
        private Bitmap frame;
        private final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        private final Rect destination = new Rect();
        private float yaw=.6f,pitch=.3f,distance=5f,lastX,lastY;
        private final ScaleGestureDetector pinch;
        private long previous;
        private float fps;
        Viewer(){
            super(MainActivity.this);
            pinch=new ScaleGestureDetector(MainActivity.this,new ScaleGestureDetector.SimpleOnScaleGestureListener(){
                @Override public boolean onScale(ScaleGestureDetector detector){distance=Math.max(3f,Math.min(12f,distance/detector.getScaleFactor()));return true;}
            });
        }
        @Override protected void onDraw(Canvas canvas){
            if(!active || handle==0 || getWidth()==0 || getHeight()==0)return;
            int w=resolution,h=Math.max(1,Math.min(2048,Math.round(w*(float)getHeight()/getWidth())));
            if(frame==null || frame.getWidth()!=w || frame.getHeight()!=h)frame=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
            long start=System.nanoTime();
            try {render(handle,frame,yaw,pitch,distance,workers);}catch(RuntimeException ex){stats.setText(ex.toString());return;}
            long end=System.nanoTime();
            destination.set(0,0,getWidth(),getHeight()); canvas.drawBitmap(frame,null,destination,paint);
            if(previous!=0){float sample=1e9f/Math.max(1,end-previous);fps=fps==0?sample:fps*.9f+sample*.1f;}
            previous=end;
            stats.setText(String.format(java.util.Locale.US,"RENZY / 007   %.1f FPS · %.1f ms CPU",fps,(end-start)/1e6));
            postInvalidateOnAnimation();
        }
        @Override public boolean onTouchEvent(MotionEvent event){
            pinch.onTouchEvent(event);
            float x=event.getX(),y=event.getY();
            if(event.getActionMasked()==MotionEvent.ACTION_MOVE && event.getPointerCount()==1 && !pinch.isInProgress()){
                yaw=(yaw+(x-lastX)*.01f)%6.283185f;pitch=Math.max(-1.5f,Math.min(1.5f,pitch+(y-lastY)*.01f));
            }
            if(event.getActionMasked()==MotionEvent.ACTION_POINTER_UP && event.getActionIndex()==0 && event.getPointerCount()>1){x=event.getX(1);y=event.getY(1);}
            lastX=x;lastY=y;return true;
        }
    }
}
