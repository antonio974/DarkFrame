package com.darkframe.nativeprobe;

import android.os.Environment;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.io.PrintWriter;
import java.util.Date;

/** DARKFRAME/NATIVE.TXT if the DARKFRAME folder exists on the card, otherwise DFNATIVE.TXT at the root. */
public final class NLog {
    private NLog() {}

    public static File file() {
        File card = Environment.getExternalStorageDirectory();
        File dir = new File(card, "DARKFRAME");
        return dir.isDirectory() ? new File(dir, "NATIVE.TXT") : new File(card, "DFNATIVE.TXT");
    }

    public static synchronized void write(String message) { write(message, null); }

    public static synchronized void write(String message, Throwable error) {
        try {
            PrintWriter out = new PrintWriter(new FileWriter(file(), true));
            try {
                out.println(new Date() + " : " + message);
                if (error != null) error.printStackTrace(out);
            } finally {
                out.close();
            }
        } catch (IOException ignored) {}
    }
}
