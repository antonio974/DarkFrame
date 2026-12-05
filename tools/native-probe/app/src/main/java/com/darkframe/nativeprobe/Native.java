package com.darkframe.nativeprobe;

/** libdfprobe.so (native/dfprobe.c). */
public final class Native {
    private Native() {}
    public static final int DECODE_SCALED = 0, DECODE_FULL = 1, RECODE_FULL = 2, RECODE_NOISE = 3;
    public static native String info();
    public static native String test(int test, String in, String out);
    public static native String parallel(String in, int threads);
    public static native int progress();
    public static native void cancel();
}
