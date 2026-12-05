# libdfprobe.so = libjpeg-turbo (static, plain C) + the probe. DFP_ROOT is the project folder (set by build.sh).
JT := $(DFP_ROOT)/vendor/libjpeg-turbo
LOCAL_PATH := $(JT)
include $(CLEAR_VARS)
LOCAL_MODULE := jpeg-turbo
LOCAL_SRC_FILES := \
  jcapimin.c jcapistd.c jccoefct.c jccolor.c jcdctmgr.c jchuff.c \
  jcicc.c jcinit.c jcmainct.c jcmarker.c jcmaster.c jcomapi.c jcparam.c \
  jcphuff.c jcprepct.c jcsample.c jctrans.c jdapimin.c jdapistd.c jdatadst.c \
  jdatasrc.c jdcoefct.c jdcolor.c jddctmgr.c jdhuff.c jdicc.c jdinput.c \
  jdmainct.c jdmarker.c jdmaster.c jdmerge.c jdphuff.c jdpostct.c jdsample.c \
  jdtrans.c jerror.c jfdctflt.c jfdctfst.c jfdctint.c jidctflt.c jidctfst.c \
  jidctint.c jidctred.c jquant1.c jquant2.c jutils.c jmemmgr.c jmemnobs.c jsimd_none.c
LOCAL_C_INCLUDES := $(DFP_ROOT)/native/jpeg-config $(JT)
LOCAL_EXPORT_C_INCLUDES := $(DFP_ROOT)/native/jpeg-config $(JT)
LOCAL_CFLAGS := -O2 -DNO_GETENV -DNO_PUTENV -Wno-attributes
LOCAL_ARM_MODE := arm
include $(BUILD_STATIC_LIBRARY)

LOCAL_PATH := $(DFP_ROOT)/native
include $(CLEAR_VARS)
LOCAL_MODULE := dfprobe
LOCAL_SRC_FILES := dfprobe.c dfprobe_jni.c
LOCAL_STATIC_LIBRARIES := jpeg-turbo
LOCAL_CFLAGS := -O2 -Wall -std=gnu99
LOCAL_ARM_MODE := arm
include $(BUILD_SHARED_LIBRARY)
