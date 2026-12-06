// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.text.Layout;
import android.text.StaticLayout;
import android.text.TextDirectionHeuristics;
import android.text.TextPaint;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;

/** Bounded software glyph mask for a canonical roster label. No game or
 * texture ownership, UI, logging, file I/O or player identity decisions.
 * A future consumer must still qualify ticket, camera, depth and GPU lease. */
public final class RoomNameRaster {
    private static final int MAX_WIDTH=768, MAX_HEIGHT=64, PAD=8;
    private RoomNameRaster(){}

    /** Big-endian u16 width, u16 height, then tightly packed row-major alpha.
     * Empty result if input, layout, bounds or visible coverage is invalid.
     * Uses Android whole-paragraph shaping and bidi, not per-byte glyphs.
     * No cache: caller owns the result; never call per frame without a
     * separately qualified bounded cache and scheduling policy. */
    public static byte[] rasterize(byte[] utf8){
        if(utf8==null||utf8.length<1||utf8.length>32)return new byte[0];
        Bitmap bitmap=null;
        try{
            String label=StandardCharsets.UTF_8.newDecoder()
                .decode(ByteBuffer.wrap(utf8)).toString();
            if(!RoomWire.name(label).equals(label))return new byte[0];
            TextPaint paint=new TextPaint(Paint.ANTI_ALIAS_FLAG);
            paint.setTypeface(Typeface.DEFAULT);
            paint.setTextSize(22f);
            paint.setColor(Color.WHITE);
            float measured=Layout.getDesiredWidth(label,paint);
            if(!(measured>0f)||measured>MAX_WIDTH-2*PAD)return new byte[0];
            int width=(int)Math.ceil(measured)+2*PAD;
            StaticLayout layout=StaticLayout.Builder.obtain(label,0,label.length(),paint,width)
                .setTextDirection(TextDirectionHeuristics.FIRSTSTRONG_LTR)
                .setAlignment(Layout.Alignment.ALIGN_CENTER)
                .setIncludePad(true).build();
            if(layout.getLineCount()!=1||layout.getLineEnd(0)!=label.length())
                return new byte[0];
            int textHeight=layout.getHeight();
            if(textHeight<=0||textHeight>MAX_HEIGHT-2*PAD)return new byte[0];
            int height=textHeight+2*PAD;
            bitmap=Bitmap.createBitmap(width,height,Bitmap.Config.ARGB_8888);
            bitmap.eraseColor(Color.TRANSPARENT);
            Canvas canvas=new Canvas(bitmap);
            canvas.translate(0f,PAD);
            layout.draw(canvas);
            int[] pixels=new int[width*height];
            bitmap.getPixels(pixels,0,width,0,0,width,height);
            byte[] result=new byte[4+pixels.length];
            result[0]=(byte)(width>>>8);result[1]=(byte)width;
            result[2]=(byte)(height>>>8);result[3]=(byte)height;
            boolean visible=false;
            for(int y=0;y<height;y++)for(int x=0;x<width;x++){
                int at=y*width+x, alpha=pixels[at]>>>24;
                // Refuse ink reaching the outer border, rather than cropping.
                if(alpha!=0&&(x==0||y==0||x==width-1||y==height-1))
                    return new byte[0];
                visible|=alpha!=0;
                result[4+at]=(byte)alpha;
            }
            return visible?result:new byte[0];
        }catch(IOException|RuntimeException unavailable){
            return new byte[0];
        }finally{
            if(bitmap!=null)bitmap.recycle();
        }
    }
}
