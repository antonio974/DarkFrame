/* JNI glue for com.darkframe.nativeprobe.Native (standard JNI names, no RegisterNatives). */
#include <jni.h>
#include "dfprobe.h"

static jstring str(JNIEnv *env, const char *s) { return (*env)->NewStringUTF(env, s); }

JNIEXPORT jstring JNICALL Java_com_darkframe_nativeprobe_Native_info(JNIEnv *env, jclass cls)
{
    char out[256];
    (void)cls;
    dfp_info(out, sizeof out);
    return str(env, out);
}

JNIEXPORT jstring JNICALL Java_com_darkframe_nativeprobe_Native_test(JNIEnv *env, jclass cls, jint test, jstring jin, jstring jout)
{
    char out[512];
    const char *in = (*env)->GetStringUTFChars(env, jin, NULL);
    const char *op = jout ? (*env)->GetStringUTFChars(env, jout, NULL) : NULL;
    (void)cls;
    dfp_test(test, in, op, out, sizeof out);
    (*env)->ReleaseStringUTFChars(env, jin, in);
    if (op) (*env)->ReleaseStringUTFChars(env, jout, op);
    return str(env, out);
}

JNIEXPORT jstring JNICALL Java_com_darkframe_nativeprobe_Native_parallel(JNIEnv *env, jclass cls, jstring jin, jint threads)
{
    char out[512];
    const char *in = (*env)->GetStringUTFChars(env, jin, NULL);
    (void)cls;
    dfp_parallel(in, threads, out, sizeof out);
    (*env)->ReleaseStringUTFChars(env, jin, in);
    return str(env, out);
}

JNIEXPORT jint JNICALL Java_com_darkframe_nativeprobe_Native_progress(JNIEnv *env, jclass cls) { (void)env; (void)cls; return dfp_progress(); }
JNIEXPORT void JNICALL Java_com_darkframe_nativeprobe_Native_cancel(JNIEnv *env, jclass cls) { (void)env; (void)cls; dfp_cancel(); }
