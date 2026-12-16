package com.fifa15vita.android;

import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.Shader;
import android.graphics.Typeface;

// Touch overlay inspired by modern mobile football games. No game assets required.
final class DesenhoFC {
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Typeface bold = Typeface.create("sans-serif-condensed", Typeface.BOLD);
    private final Typeface medium = Typeface.create("sans-serif-medium", Typeface.NORMAL);
    private static int alpha(int color, int a) {
        return (color & 0xffffff) | ((Color.alpha(color) * a / 255) << 24);
    }
    private void fill(Canvas c,float x,float y,float r,int color,int a) {
        p.setShader(null); p.setStyle(Paint.Style.FILL); p.setColor(alpha(color,a)); c.drawCircle(x,y,r,p);
    }
    private void ring(Canvas c,float x,float y,float r,float w,int color,int a) {
        p.setShader(null);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(w);p.setColor(alpha(color,a));c.drawCircle(x,y,r,p);
        p.setStyle(Paint.Style.FILL);
    }
    private void label(Canvas c,String text,float x,float y,float r,int color,int a,boolean primary) {
        p.setShader(null);p.setStyle(Paint.Style.FILL);p.setTypeface(primary?bold:medium);
        p.setTextAlign(Paint.Align.CENTER);p.setTextSize(r*(primary?.37f:.27f));
        float w=p.measureText(text);if(w>r*1.73f)p.setTextSize(p.getTextSize()*r*1.73f/w);
        p.setColor(alpha(color,a));p.setShadowLayer(r*.06f,0,r*.03f,alpha(0xff000000,a));
        c.drawText(text,x,y-(p.ascent()+p.descent())/2,p);p.clearShadowLayer();
    }
    private static int shade(int color,float amount) {
        return Color.rgb(Math.min(255,Math.round(Color.red(color)*amount)),
                Math.min(255,Math.round(Color.green(color)*amount)),
                Math.min(255,Math.round(Color.blue(color)*amount)));
    }
    void button(Canvas c,float x,float y,float radius,String main,String defense,int accent,boolean pressed,int a,String symbol) {
        float r=radius*(pressed?.94f:1f);
        fill(c,x,y+r*.09f,r*1.08f,0x99000000,a);
        ring(c,x,y,r*1.08f,r*.13f,shade(accent,1.35f),a);
        p.setStyle(Paint.Style.FILL);
        p.setShader(new RadialGradient(x-r*.30f,y-r*.34f,r*1.55f,
                new int[]{alpha(shade(accent,1.75f),a),alpha(accent,a),alpha(shade(accent,.28f),a)},
                new float[]{0f,.54f,1f},Shader.TileMode.CLAMP));
        c.drawCircle(x,y,r,p);
        p.setShader(null);
        ring(c,x,y,r*.97f,r*.055f,0xfff1f8fb,a);
        ring(c,x,y,r*.84f,r*.035f,shade(accent,1.55f),a);
        if(defense!=null) {
            label(c,main,x,y-r*.16f,r,0xfff5faff,a,true);
            p.setColor(alpha(0x88d1e2ea,a));p.setStrokeWidth(r*.025f);
            c.drawLine(x-r*.52f,y+r*.12f,x+r*.52f,y+r*.12f,p);
            label(c,defense,x,y+r*.36f,r,0xffffd47a,a,false);
        } else label(c,main,x,y,r,0xfff5faff,a,true);
        if(symbol!=null) badge(c,x+r*.69f,y-r*.69f,r*.33f,symbol,a);
    }
    private void badge(Canvas c,float x,float y,float r,String text,int a) {
        fill(c,x,y,r,0xe20d141a,a);
        ring(c,x,y,r*.97f,Math.max(1f,r*.10f),0xfff4f8fa,a);
        p.setShader(null);p.setStyle(Paint.Style.FILL);p.setTypeface(bold);p.setTextAlign(Paint.Align.CENTER);
        p.setTextSize(r*(text.length()>1?.76f:1.22f));p.setColor(alpha(0xffffffff,a));
        c.drawText(text,x,y-(p.ascent()+p.descent())/2,p);
    }
    void stick(Canvas c,float x,float y,float r,float kx,float ky,boolean pressed,String side,int a) {
        fill(c,x,y,r,0x77152028,a);ring(c,x,y,r*.97f,r*.045f,0x9bd9edf3,a);
        ring(c,x,y,r*.73f,r*.025f,0x55ebfaff,a);
        float k=r*.49f, tx=x+kx*r*.52f,ty=y+ky*r*.52f;
        fill(c,tx,ty+k*.07f,k*1.03f,0x60000000,a);
        p.setStyle(Paint.Style.FILL);
        p.setShader(new RadialGradient(tx-k*.22f,ty-k*.28f,k*1.5f,
                new int[]{alpha(0xffeefbff,a),alpha(0xc78fa9b6,a),alpha(0x9634414a,a)},
                new float[]{0,.48f,1},Shader.TileMode.CLAMP));
        c.drawCircle(tx,ty,k,p);p.setShader(null);
        ring(c,tx,ty,k*.94f,k*.07f,0xade8f6ff,a);
        String tag="R".equals(side)?"R3":"L3";
        badge(c,x+r*.67f,y-r*.67f,r*.27f,tag,a);
    }
}