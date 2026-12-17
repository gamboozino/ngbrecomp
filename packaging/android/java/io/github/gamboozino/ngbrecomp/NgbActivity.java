package io.github.gamboozino.ngbrecomp;

import android.app.AlertDialog;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.os.Environment;
import android.os.ParcelFileDescriptor;
import android.os.Process;
import android.provider.DocumentsContract;
import android.system.Os;
import android.widget.Toast;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

import org.libsdl.app.SDLActivity;

/* SDL's activity, loading the game (libmain.so, src/android_main.c) after SDL itself -- or the arcade's program
 * the game launched (libtrilogy.so, libtomoe.so: src/launch.c); and what the first start needs to install the game
 * from the player's disc image (src/android_install.c calls these): the system's file picker, which gives the app
 * the one file chosen (no storage permission), and the SD card. */
public class NgbActivity extends SDLActivity {
    private static final int PICK_DISC = 0x4E47;
    private static final int IMPORT_SAVES_ZIP = 0x4E48;
    private static final int IMPORT_SAVES_DIR = 0x4E49;
    private static final int EXPORT_SAVES = 0x4E4A;
    private static final long MAX_IMPORT_BYTES = 128L * 1024 * 1024;
    static final String EXTRA_LIB = "io.github.gamboozino.ngbrecomp.LIB";
    static final String EXTRA_ENV = "io.github.gamboozino.ngbrecomp.ENV";
    private volatile String mPicked;
    private volatile boolean mPickDone;
    private final AtomicBoolean mSaveBusy = new AtomicBoolean(false);

    private String mLib = "main";

    /* Started by relaunch: the library to run, and the variables the program that launched it left ("NAME=value",
     * each ended by a 0 byte, UTF-8), set before SDL loads the library and starts it. Only at that start: the activity
     * made again later (the app ended in the background and brought back) gets its first intent again, and would
     * otherwise boot as a return from the arcade or into the arcade; so not with a saved state, and taken out of the
     * intent once used. */
    @Override
    protected void onCreate(Bundle state) {
        Intent intent = getIntent();
        String lib = state == null && intent != null ? intent.getStringExtra(EXTRA_LIB) : null;
        byte[] env = state == null && intent != null ? intent.getByteArrayExtra(EXTRA_ENV) : null;
        if (lib != null && lib.matches("main|trilogy|tomoe"))
            mLib = lib;
        for (int i = 0, start = 0; env != null && i < env.length; i++) {
            if (env[i] != 0)
                continue;
            String kv = new String(env, start, i - start, StandardCharsets.UTF_8);
            start = i + 1;
            int eq = kv.indexOf('=');
            if (eq > 0) {
                try {
                    Os.setenv(kv.substring(0, eq), kv.substring(eq + 1), true);
                } catch (Exception e) {
                }
            }
        }
        if (intent != null && (intent.hasExtra(EXTRA_LIB) || intent.hasExtra(EXTRA_ENV))) {
            Intent plain = new Intent(intent);
            plain.removeExtra(EXTRA_LIB);
            plain.removeExtra(EXTRA_ENV);
            setIntent(plain);
        }
        super.onCreate(state);
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", mLib };
    }

    /* Another of the app's programs in place of this one (src/launch.c, as an exec on the desktop): the process
     * ended and the activity started again in a new one, running lib with env. A small activity in a process of
     * its own does it (NgbRelaunch): this one cannot start itself again from the process being ended. */
    public void relaunch(String lib, byte[] env) {
        Intent next = new Intent(this, NgbActivity.class);
        next.putExtra(EXTRA_LIB, lib);
        next.putExtra(EXTRA_ENV, env);
        next.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        Intent i = new Intent(this, NgbRelaunch.class);
        i.putExtra(NgbRelaunch.EXTRA_NEXT, next);
        i.putExtra(NgbRelaunch.EXTRA_PID, Process.myPid());
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        startActivity(i);
    }

    /* The system's file picker, for the disc image: pickDone() turns true when it closes, pickedPath() is then
     * the file's path, or null */
    public void pickDisc() {
        mPicked = null;
        mPickDone = false;
        runOnUiThread(() -> {
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
            try {
                startActivityForResult(i, PICK_DISC);
            } catch (Exception e) {
                mPickDone = true;
            }
        });
    }

    public boolean pickDone() {
        return mPickDone;
    }

    public String pickedPath() {
        return mPicked;
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        if (request == PICK_DISC) {   /* (off the UI thread: a cloud file is fetched whole when opened) */
            final Uri uri = result == RESULT_OK && data != null ? data.getData() : null;
            new Thread(() -> {
                mPicked = uri != null ? pathOf(uri) : null;
                mPickDone = true;
            }).start();
            return;
        }
        if (request == IMPORT_SAVES_ZIP || request == IMPORT_SAVES_DIR || request == EXPORT_SAVES) {
            final Uri uri = result == RESULT_OK && data != null ? data.getData() : null;
            if (uri == null) {
                mSaveBusy.set(false);
                return;
            }
            new Thread(() -> {
                try {
                    if (request == EXPORT_SAVES)
                        doExportSaves(uri);
                    else if (request == IMPORT_SAVES_ZIP)
                        doImportSavesZip(uri);
                    else
                        doImportSavesDir(uri);
                } finally {
                    mSaveBusy.set(false);
                }
            }).start();
            return;
        }
        super.onActivityResult(request, result, data);
    }

    /* The file by its path where the app can read it there; else (most often, with no storage permission) an open
     * descriptor's, /proc/self/fd/N, which the installer takes for a disc image */
    private String pathOf(Uri uri) {
        try {
            if (DocumentsContract.isDocumentUri(this, uri)) {
                String id = DocumentsContract.getDocumentId(uri);
                if ("com.android.externalstorage.documents".equals(uri.getAuthority()) && id.indexOf(':') > 0) {
                    String volume = id.substring(0, id.indexOf(':')), rel = id.substring(id.indexOf(':') + 1);
                    File f = new File("primary".equalsIgnoreCase(volume)
                                          ? Environment.getExternalStorageDirectory().getPath()
                                          : "/storage/" + volume, rel);
                    if (f.canRead())
                        return f.getPath();
                }
                if (id.startsWith("raw:") && new File(id.substring(4)).canRead())
                    return id.substring(4);
                if (id.startsWith("home:")) {   /* (the Documents folder) */
                    File f = new File(Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOCUMENTS),
                                      id.substring(5));
                    if (f.canRead())
                        return f.getPath();
                }
            }
            ParcelFileDescriptor p = getContentResolver().openFileDescriptor(uri, "r");
            return p == null ? null : "/proc/self/fd/" + p.detachFd();
        } catch (Exception e) {
            return null;
        }
    }

    /* The app's own folder on a removable SD card, if one is in (no permission needed there), or null */
    public String sdCardFolder() {
        File[] dirs = getExternalFilesDirs(null);
        for (int i = 1; dirs != null && i < dirs.length; i++)
            if (dirs[i] != null && Environment.isExternalStorageRemovable(dirs[i]) &&
                Environment.MEDIA_MOUNTED.equals(Environment.getExternalStorageState(dirs[i])))
                return dirs[i].getPath();
        return null;
    }

    /* ---- Save import/export (RECOMP SETTINGS > Saves) ---- */

    private void showToast(final String msg) {
        runOnUiThread(() -> Toast.makeText(this, msg, Toast.LENGTH_LONG).show());
    }

    private File saveBaseDir() {
        File ext = getExternalFilesDir(null);
        return ext != null ? ext : getFilesDir();
    }

    private File titleSaveDir() {
        File ud = new File(saveBaseDir(), "UserData");
        File[] kids = ud.listFiles();
        if (kids != null) {
            for (File f : kids) {
                if (f.isDirectory() && f.getName().equalsIgnoreCase("5443000d"))
                    return f;
            }
        }
        return new File(ud, "5443000d");
    }

    private static boolean hasFiles(File dir) {
        if (dir == null || !dir.isDirectory())
            return false;
        File[] kids = dir.listFiles();
        if (kids == null)
            return false;
        for (File f : kids) {
            if (f.isFile() || (f.isDirectory() && hasFiles(f)))
                return true;
        }
        return false;
    }

    public void exportSaves() {
        if (!mSaveBusy.compareAndSet(false, true))
            return;
        if (!hasFiles(titleSaveDir())) {
            mSaveBusy.set(false);
            showToast("No saves found to export.");
            return;
        }
        runOnUiThread(() -> {
            Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("application/zip");
            i.putExtra(Intent.EXTRA_TITLE, "NinjaGaidenBlack-saves.zip");
            try {
                startActivityForResult(i, EXPORT_SAVES);
            } catch (Exception e) {
                mSaveBusy.set(false);
                showToast("Could not open file picker.");
            }
        });
    }

    public void importSaves() {
        if (!mSaveBusy.compareAndSet(false, true))
            return;
        runOnUiThread(() -> {
            try {
                final String[] items = { "From .zip archive", "From folder" };
                new AlertDialog.Builder(this)
                    .setTitle("Import Saves")
                    .setItems(items, (dialog, which) -> {
                        Intent i;
                        int req;
                        if (which == 0) {
                            i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                            i.addCategory(Intent.CATEGORY_OPENABLE);
                            i.setType("*/*");
                            req = IMPORT_SAVES_ZIP;
                        } else {
                            i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
                            req = IMPORT_SAVES_DIR;
                        }
                        try {
                            startActivityForResult(i, req);
                        } catch (Exception e) {
                            mSaveBusy.set(false);
                            showToast("Could not open file picker.");
                        }
                    })
                    .setNegativeButton("Cancel", (d, w) -> mSaveBusy.set(false))
                    .setOnCancelListener(d -> mSaveBusy.set(false))
                    .show();
            } catch (Exception e) {
                mSaveBusy.set(false);
            }
        });
    }

    private static void deleteTree(File f) {
        if (f == null || !f.exists())
            return;
        if (f.isDirectory()) {
            File[] kids = f.listFiles();
            if (kids != null) {
                for (File k : kids)
                    deleteTree(k);
            }
        }
        f.delete();
    }

    private static boolean isSaveFileName(String name) {
        String low = name.toLowerCase(Locale.US);
        return low.equals("savemeta.xbx") || low.equals("titlemeta.xbx") ||
               low.equals("sys.dat") || low.endsWith(".sav") || low.endsWith(".xbx");
    }

    private static String normalizeSaveRelPath(String raw) {
        if (raw == null)
            return null;
        String s = raw.replace('\\', '/');
        while (s.startsWith("/"))
            s = s.substring(1);
        if (s.isEmpty() || s.endsWith("/"))
            return null;
        String[] parts = s.split("/");
        int start = 0;
        for (int i = 0; i < parts.length; i++) {
            if (parts[i].equals("..") || parts[i].equals(".") || parts[i].isEmpty() ||
                parts[i].equals("__MACOSX"))
                return null;
            if (parts[i].equalsIgnoreCase("5443000d"))
                start = i + 1;
        }
        if (start >= parts.length)
            return null;
        String leaf = parts[parts.length - 1];
        if (leaf.startsWith("._") || leaf.equals(".DS_Store"))
            return null;
        StringBuilder sb = new StringBuilder();
        for (int i = start; i < parts.length; i++) {
            if (i > start)
                sb.append('/');
            sb.append(parts[i]);
        }
        return sb.toString();
    }

    private static int zipDir(File dir, String prefix, ZipOutputStream zos, byte[] buf) throws IOException {
        File[] kids = dir.listFiles();
        if (kids == null)
            return 0;
        int count = 0;
        for (File f : kids) {
            String entryName = prefix + f.getName();
            if (f.isDirectory()) {
                count += zipDir(f, entryName + "/", zos, buf);
            } else if (f.isFile()) {
                zos.putNextEntry(new ZipEntry(entryName));
                try (FileInputStream fis = new FileInputStream(f)) {
                    int n;
                    while ((n = fis.read(buf)) > 0)
                        zos.write(buf, 0, n);
                }
                zos.closeEntry();
                count++;
            }
        }
        return count;
    }

    private void deleteDocumentQuietly(Uri uri) {
        try {
            DocumentsContract.deleteDocument(getContentResolver(), uri);
        } catch (Exception e) {
        }
    }

    private void doExportSaves(Uri uri) {
        File dir = titleSaveDir();
        if (!hasFiles(dir)) {
            deleteDocumentQuietly(uri);
            showToast("No saves found to export.");
            return;
        }
        int count = 0;
        boolean ok = false;
        try (OutputStream os = getContentResolver().openOutputStream(uri, "wt");
             ZipOutputStream zos = os != null ? new ZipOutputStream(os) : null) {
            if (zos == null) {
                showToast("Could not write to chosen file.");
                return;
            }
            byte[] buf = new byte[65536];
            count = zipDir(dir, "5443000d/", zos, buf);
            ok = count > 0;
        } catch (Exception e) {
            deleteDocumentQuietly(uri);
            showToast("Export failed: " + e.getMessage());
            return;
        }
        if (!ok) {
            deleteDocumentQuietly(uri);
            showToast("No saves found to export.");
        } else {
            showToast("Exported " + count + " save files.");
        }
    }

    private void finishImport(File tmp, int files, boolean foundSave) {
        if (files == 0 || !foundSave) {
            deleteTree(tmp);
            showToast("No Ninja Gaiden Black saves found.");
            return;
        }
        File dest = titleSaveDir();
        File parent = dest.getParentFile();
        if (parent != null && !parent.exists())
            parent.mkdirs();
        File bak = new File(parent, "5443000d.bak");
        deleteTree(bak);
        boolean hadDest = dest.exists();
        if (hadDest && !dest.renameTo(bak)) {
            deleteTree(tmp);
            showToast("Could not replace existing saves.");
            return;
        }
        if (!tmp.renameTo(dest)) {
            if (hadDest)
                bak.renameTo(dest);
            deleteTree(tmp);
            showToast("Could not finalize imported saves.");
            return;
        }
        deleteTree(bak);
        final int n = files;
        runOnUiThread(() -> {
            Toast.makeText(this, "Imported " + n + " save files. Restarting...", Toast.LENGTH_LONG).show();
            relaunch("main", new byte[0]);
        });
    }

    private void doImportSavesZip(Uri uri) {
        File ud = new File(saveBaseDir(), "UserData");
        ud.mkdirs();
        File tmp = new File(ud, "5443000d.import_tmp");
        deleteTree(tmp);
        tmp.mkdirs();
        int files = 0;
        boolean foundSave = false;
        long total = 0;
        byte[] buf = new byte[65536];
        try (InputStream is = getContentResolver().openInputStream(uri);
             ZipInputStream zis = is != null ? new ZipInputStream(is) : null) {
            if (zis == null) {
                deleteTree(tmp);
                showToast("Could not read chosen archive.");
                return;
            }
            ZipEntry ze;
            while ((ze = zis.getNextEntry()) != null) {
                if (ze.isDirectory())
                    continue;
                String rel = normalizeSaveRelPath(ze.getName());
                if (rel == null)
                    continue;
                File out = new File(tmp, rel);
                File outParent = out.getParentFile();
                if (outParent != null && !outParent.exists())
                    outParent.mkdirs();
                try (FileOutputStream fos = new FileOutputStream(out)) {
                    int n;
                    while ((n = zis.read(buf)) > 0) {
                        total += n;
                        if (total > MAX_IMPORT_BYTES)
                            throw new IOException("Archive too large to be save data.");
                        fos.write(buf, 0, n);
                    }
                }
                if (isSaveFileName(out.getName()))
                    foundSave = true;
                files++;
            }
        } catch (Exception e) {
            deleteTree(tmp);
            showToast("Import failed: " + e.getMessage());
            return;
        }
        finishImport(tmp, files, foundSave);
    }

    private static final String[] TREE_COLS = {
        DocumentsContract.Document.COLUMN_DOCUMENT_ID,
        DocumentsContract.Document.COLUMN_DISPLAY_NAME,
        DocumentsContract.Document.COLUMN_MIME_TYPE,
    };

    private String findTitleChildDocId(Uri treeUri, String docId, int depth) {
        if (depth > 2)
            return null;
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, docId);
        try (Cursor c = getContentResolver().query(children, TREE_COLS, null, null, null)) {
            if (c == null)
                return null;
            while (c.moveToNext()) {
                String cid = c.getString(0);
                String name = c.getString(1);
                String mime = c.getString(2);
                if (!DocumentsContract.Document.MIME_TYPE_DIR.equals(mime) || name == null)
                    continue;
                if (name.equalsIgnoreCase("5443000d"))
                    return cid;
                if (name.equalsIgnoreCase("UserData") || name.equalsIgnoreCase("UDATA")) {
                    String deeper = findTitleChildDocId(treeUri, cid, depth + 1);
                    if (deeper != null)
                        return deeper;
                }
            }
        } catch (Exception e) {
        }
        return null;
    }

    private void copyTreeDir(Uri treeUri, String docId, File destDir, int[] counts, long[] total, byte[] buf)
            throws IOException {
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, docId);
        try (Cursor c = getContentResolver().query(children, TREE_COLS, null, null, null)) {
            if (c == null)
                return;
            while (c.moveToNext()) {
                String cid = c.getString(0);
                String name = c.getString(1);
                String mime = c.getString(2);
                if (name == null || name.isEmpty() || name.equals(".") || name.equals("..") ||
                    name.equals("__MACOSX") || name.startsWith("._") || name.equals(".DS_Store") ||
                    name.indexOf('/') >= 0 || name.indexOf('\\') >= 0)
                    continue;
                File out = new File(destDir, name);
                if (DocumentsContract.Document.MIME_TYPE_DIR.equals(mime)) {
                    out.mkdirs();
                    copyTreeDir(treeUri, cid, out, counts, total, buf);
                } else {
                    Uri docUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, cid);
                    try (InputStream is = getContentResolver().openInputStream(docUri);
                         FileOutputStream fos = is != null ? new FileOutputStream(out) : null) {
                        if (fos == null)
                            continue;
                        int n;
                        while ((n = is.read(buf)) > 0) {
                            total[0] += n;
                            if (total[0] > MAX_IMPORT_BYTES)
                                throw new IOException("Folder too large to be save data.");
                            fos.write(buf, 0, n);
                        }
                    }
                    if (isSaveFileName(name))
                        counts[1] = 1;
                    counts[0]++;
                }
            }
        }
    }

    private void doImportSavesDir(Uri treeUri) {
        File ud = new File(saveBaseDir(), "UserData");
        ud.mkdirs();
        File tmp = new File(ud, "5443000d.import_tmp");
        deleteTree(tmp);
        tmp.mkdirs();
        int[] counts = { 0, 0 };   /* [0] file count, [1] foundSave */
        long[] total = { 0 };
        byte[] buf = new byte[65536];
        try {
            String rootId = DocumentsContract.getTreeDocumentId(treeUri);
            String titleId = findTitleChildDocId(treeUri, rootId, 0);
            copyTreeDir(treeUri, titleId != null ? titleId : rootId, tmp, counts, total, buf);
        } catch (Exception e) {
            deleteTree(tmp);
            showToast("Import failed: " + e.getMessage());
            return;
        }
        finishImport(tmp, counts[0], counts[1] != 0);
    }
}
