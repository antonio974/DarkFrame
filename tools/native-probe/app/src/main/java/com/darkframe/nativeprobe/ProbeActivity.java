package com.darkframe.nativeprobe;

import android.content.Intent;
import android.content.IntentFilter;
import android.os.BatteryManager;
import android.os.Bundle;
import android.os.Environment;
import android.os.Handler;
import android.view.KeyEvent;
import android.widget.TextView;
import com.sony.scalar.sysutil.ScalarInput;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;

/**
 * DarkFrame native probe (step 1 of the in-camera JPEG development plan).
 * Does a native library load on the camera, and how fast is libjpeg-turbo on the newest JPEG of the card?
 *
 *   centre  run the tests (about 2-5 minutes on a 36 MP JPEG)
 *   trash   quit
 * Everything goes to DARKFRAME/NATIVE.TXT (or DFNATIVE.TXT at the root of the card).
 */
public class ProbeActivity extends BaseActivity {
    private final Handler handler = new Handler();
    private TextView text;
    private final StringBuilder shown = new StringBuilder();
    private boolean loaded, running;
    private File jpeg;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        text = new TextView(this);
        text.setTextColor(0xFFFFFFFF);
        text.setBackgroundColor(0xFF000000);
        text.setTextSize(13);
        text.setPadding(12, 12, 12, 12);
        setContentView(text);
        final Thread.UncaughtExceptionHandler previous = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
            @Override
            public void uncaughtException(Thread thread, Throwable error) {
                NLog.write("Crash: " + error, error);
                if (previous != null) previous.uncaughtException(thread, error);
            }
        });
        show("===== DF Native Probe 0.1 =====");
        show("Android " + android.os.Build.VERSION.RELEASE + ", " + android.os.Build.MODEL + ", ABI " + android.os.Build.CPU_ABI
                + ", " + (Runtime.getRuntime().maxMemory() / 1048576) + " MB Java heap");
        cpuInfo();
        try {
            System.loadLibrary("dfprobe");
            loaded = true;
            show(Native.info());
        } catch (Throwable t) {
            show("LOAD FAILED: " + t);
            NLog.write("load failed", t);
        }
        jpeg = newestJpeg();
        show(jpeg == null ? "No JPEG found in DCIM: take a photo in RAW+JPEG or JPEG first." : "Test photo: " + jpeg + " (" + jpeg.length() / 1024 + " KB)");
        show("Battery " + battery() + "%");
        show(loaded && jpeg != null ? "Centre: run the tests (2-5 min).  Trash: quit." : "Trash: quit.");
    }

    private void show(final String line) {
        NLog.write(line);
        handler.post(new Runnable() {
            @Override public void run() {
                shown.append(line).append('\n');
                text.setText(shown);
            }
        });
    }

    private void cpuInfo() {
        try {
            BufferedReader r = new BufferedReader(new FileReader("/proc/cpuinfo"));
            String l;
            StringBuilder s = new StringBuilder();
            while ((l = r.readLine()) != null)
                if (l.startsWith("Processor") || l.startsWith("Features") || l.startsWith("CPU part") || l.startsWith("BogoMIPS"))
                    if (s.indexOf(l) < 0) s.append(l.replaceAll("\\s+", " ")).append(" | ");
            r.close();
            show("cpuinfo: " + s);
        } catch (Exception e) {
            show("cpuinfo: " + e);
        }
    }

    private int battery() {
        try {
            Intent b = registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            int level = b.getIntExtra(BatteryManager.EXTRA_LEVEL, -1), scale = b.getIntExtra(BatteryManager.EXTRA_SCALE, -1);
            return level >= 0 && scale > 0 ? level * 100 / scale : -1;
        } catch (Exception e) {
            return -1;
        }
    }

    /** Newest .JPG in the highest DCIM/xxxMSDCF folder. */
    private static File newestJpeg() {
        File dcim = new File(Environment.getExternalStorageDirectory(), "DCIM");
        File[] dirs = dcim.listFiles();
        File best = null;
        if (dirs == null) return null;
        for (File d : dirs) {
            File[] files = d.isDirectory() ? d.listFiles() : null;
            if (files == null) continue;
            for (File f : files)
                if (f.getName().toUpperCase().endsWith(".JPG") && (best == null || f.lastModified() > best.lastModified())) best = f;
        }
        return best;
    }

    private void keepAwake(boolean on) {
        Intent intent = new Intent("com.android.server.DAConnectionManagerService.apo");
        intent.putExtra("apo_info", on ? "APO/NO" : "APO/NORMAL");
        sendBroadcast(intent);
    }

    @Override
    protected boolean onEnterKeyDown() {
        if (!loaded || jpeg == null || running) return true;
        running = true;
        keepAwake(true);
        final File out = new File(Environment.getExternalStorageDirectory(), "DFNATIVE.JPG");
        new Thread(new Runnable() {
            @Override public void run() {
                try {
                    int b0 = battery();
                    long t0 = System.currentTimeMillis();
                    show("--- tests on " + jpeg.getName() + ", battery " + b0 + "% ---");
                    show(Native.test(Native.DECODE_SCALED, jpeg.getPath(), null));
                    show(Native.test(Native.DECODE_FULL, jpeg.getPath(), null));
                    show(Native.test(Native.RECODE_FULL, jpeg.getPath(), out.getPath()));
                    show(Native.test(Native.RECODE_NOISE, jpeg.getPath(), out.getPath()));
                    show(Native.parallel(jpeg.getPath(), 1));
                    show(Native.parallel(jpeg.getPath(), 2));
                    show(Native.parallel(jpeg.getPath(), 4));
                    int b1 = battery();
                    show("--- done in " + (System.currentTimeMillis() - t0) / 1000 + " s, battery " + b0 + "% -> " + b1
                            + "%. Output kept as DFNATIVE.JPG (with noise). Trash: quit. ---");
                } catch (Throwable t) {
                    show("FAILED: " + t);
                    NLog.write("run failed", t);
                } finally {
                    keepAwake(false);
                    running = false;
                }
            }
        }, "probe").start();
        return true;
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        int sc = event.getScanCode();
        if (sc == ScalarInput.ISV_KEY_DELETE || sc == ScalarInput.ISV_KEY_SK2) {
            if (running) Native.cancel();
            keepAwake(false);
            forgetAppInfo();
            finish();
            return true;
        }
        return super.onKeyDown(keyCode, event);
    }
}
