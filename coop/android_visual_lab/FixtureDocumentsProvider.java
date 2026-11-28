// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package org.bocoop.black.fixture;

import android.database.Cursor;
import android.database.MatrixCursor;
import android.os.CancellationSignal;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract.Document;
import android.provider.DocumentsContract.Root;
import android.provider.DocumentsProvider;
import android.util.Log;
import java.io.File;
import java.io.FileNotFoundException;

/** Read-only owner ISO fixture. Android SAF grants the target access normally. */
public final class FixtureDocumentsProvider extends DocumentsProvider {
    private static final String[] ROOTS={Root.COLUMN_ROOT_ID,Root.COLUMN_DOCUMENT_ID,
        Root.COLUMN_TITLE,Root.COLUMN_FLAGS,Root.COLUMN_MIME_TYPES};
    private static final String[] DOCUMENTS={Document.COLUMN_DOCUMENT_ID,
        Document.COLUMN_DISPLAY_NAME,Document.COLUMN_MIME_TYPE,Document.COLUMN_FLAGS,
        Document.COLUMN_SIZE};
    @Override public boolean onCreate(){return true;}
    private File image(){return new File(getContext().getFilesDir(),"game.iso");}
    @Override public Cursor queryRoots(String[] projection){
        Log.i("BoFixture","ROOT_QUERY file_present="+image().isFile()+" size="+image().length());
        MatrixCursor out=new MatrixCursor(projection==null?ROOTS:projection);
        out.newRow().add(Root.COLUMN_ROOT_ID,"black-fixture")
            .add(Root.COLUMN_DOCUMENT_ID,"root").add(Root.COLUMN_TITLE,"BLACK Lab ISO")
            .add(Root.COLUMN_FLAGS,Root.FLAG_LOCAL_ONLY)
            .add(Root.COLUMN_MIME_TYPES,"*/*");
        return out;
    }
    private void row(MatrixCursor out,String id)throws FileNotFoundException{
        if(!id.equals("root")&&!id.equals("image"))throw new FileNotFoundException();
        boolean directory=id.equals("root");
        out.newRow().add(Document.COLUMN_DOCUMENT_ID,id)
            .add(Document.COLUMN_DISPLAY_NAME,directory?"BLACK Lab ISO":"game.iso")
            .add(Document.COLUMN_MIME_TYPE,directory?Document.MIME_TYPE_DIR:"application/octet-stream")
            .add(Document.COLUMN_FLAGS,0).add(Document.COLUMN_SIZE,directory?0:image().length());
    }
    @Override public Cursor queryDocument(String id,String[] projection)throws FileNotFoundException{
        Log.i("BoFixture","DOCUMENT_QUERY kind="+(id.equals("root")?"root":"other")
            +" file_present="+image().isFile()+" size="+image().length());
        MatrixCursor out=new MatrixCursor(projection==null?DOCUMENTS:projection);
        row(out,id);
        Log.i("BoFixture","DOCUMENT_QUERY_RETURN rows="+out.getCount());
        return out;
    }
    @Override public Cursor queryChildDocuments(String parent,String[] projection,String sort)
            throws FileNotFoundException{
        Log.i("BoFixture","CHILD_QUERY_ENTER root_parent="+("root".equals(parent)));
        if(!parent.equals("root"))throw new FileNotFoundException();
        MatrixCursor out=new MatrixCursor(projection==null?DOCUMENTS:projection);
        boolean present=image().isFile();
        Log.i("BoFixture","CHILD_QUERY file_present="+present+" size="+image().length());
        if(present)row(out,"image");
        return out;
    }
    @Override public Cursor queryChildDocuments(String parent,String[] projection,Bundle arguments)
            throws FileNotFoundException{
        Log.i("BoFixture","CHILD_QUERY_BUNDLE_ENTER");
        return super.queryChildDocuments(parent,projection,arguments);
    }
    @Override public ParcelFileDescriptor openDocument(String id,String mode,CancellationSignal signal)
            throws FileNotFoundException{
        if(!id.equals("image")||!mode.equals("r"))throw new FileNotFoundException();
        Log.i("BoFixture","READ_ONLY_DOCUMENT_OPEN");
        return ParcelFileDescriptor.open(image(),ParcelFileDescriptor.MODE_READ_ONLY);
    }
}
