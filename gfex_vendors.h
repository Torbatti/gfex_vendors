#ifndef GFEX_VENDORS_H
#define GFEX_VENDORS_H

/* OPENGL */
#if defined(GFEX_BACKEND_OPENGL_V10)
#define GFEX_BACKEND
#include "include/gl-10.h"
#endif
#if defined(GFEX_BACKEND_OPENGL_V11)
#define GFEX_BACKEND
#include "include/gl-11.h"
#endif
#if defined(GFEX_BACKEND_OPENGL_V21)
#define GFEX_BACKEND
#include "include/gl-21.h"
#endif
#if defined(GFEX_BACKEND_OPENGL_V33)
#define GFEX_BACKEND
#include "include/gl-33.h"
#endif

/* OPENGLES */
#if defined(GFEX_BACKEND_OPENGLES_V20)
#define GFEX_BACKEND
#include "include/gles2-20.h"
#endif
#if defined(GFEX_BACKEND_OPENGLES_V30)
#define GFEX_BACKEND
#include "include/gles2-30.h"
#endif

/* VULKAN*/
#if defined(GFEX_BACKEND_VULKAN_V10)
#define GFEX_BACKEND
#include "include/vulkan-10.h"
#endif
#if defined(GFEX_BACKEND_VULKAN_V11)
#define GFEX_BACKEND
#include "include/vulkan-11.h"
#endif
#if defined(GFEX_BACKEND_VULKAN_V12)
#define GFEX_BACKEND
#include "include/vulkan-12.h"
#endif
#if defined(GFEX_BACKEND_VULKAN_V13)
#define GFEX_BACKEND
#include "include/vulkan-13.h"
#endif
#if defined(GFEX_BACKEND_VULKAN_V14)
#define GFEX_BACKEND
#include "include/vulkan-14.h"
#endif

/* CONTEXT GLUE */
#if defined(GFEX_CONTEXT_EGL_V10)
#define GFEX_CONTEXT
#include "include/egl-10.h"
#endif
#if defined(GFEX_CONTEXT_EGL_V15)
#define GFEX_CONTEXT
#include "include/egl-15.h"
#endif
#if defined(GFEX_CONTEXT_GLX_V10)
#define GFEX_CONTEXT
#include "include/glx-10.h"
#endif
#if defined(GFEX_CONTEXT_GLX_V15X)
#define GFEX_CONTEXT
#include "include/glx-15x.h"
#endif
#if defined(GFEX_CONTEXT_WGL_V10)
#define GFEX_CONTEXT
#include "include/wgl-10.h"
#endif
#if defined(GFEX_CONTEXT_WGL_V10X)
#define GFEX_CONTEXT
#include "include/wgl-10x.h"
#endif

#endif
