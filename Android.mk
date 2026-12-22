LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := garena_util
LOCAL_SRC_FILES := modmenu.cpp
LOCAL_CPPFLAGS := -std=c++20 -O2
LOCAL_LDLIBS := -llog
include $(BUILD_SHARED_LIBRARY)
