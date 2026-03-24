#include "gstcefsrc.h"
#include "../cef/cef_handler.h"
#include "../common/frame_queue.h"
#include <gst/video/video.h>
#include <vector>

GST_DEBUG_CATEGORY_STATIC (gst_cef_src_debug);
#define GST_CAT_DEFAULT gst_cef_src_debug

enum {
  PROP_0,
  PROP_URL,
  PROP_WIDTH,
  PROP_HEIGHT,
  PROP_FPS,
  PROP_TRANSPARENT
};

#define DEFAULT_URL "about:blank"
#define DEFAULT_WIDTH 1280
#define DEFAULT_HEIGHT 720
#define DEFAULT_FPS 30
#define DEFAULT_TRANSPARENT TRUE

// Caps for the source (BGRA)
static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE ("src",
    GST_PAD_SRC,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS ("video/x-raw, "
        "format = (string) BGRA, "
        "width = (int) [ 1, MAX ], "
        "height = (int) [ 1, MAX ], "
        "framerate = (fraction) [ 1/1, MAX ]")
);

#define gst_cef_src_parent_class parent_class
G_DEFINE_TYPE (GstCefSrc, gst_cef_src, GST_TYPE_PUSH_SRC);
GST_ELEMENT_REGISTER_DEFINE(cefsrc, "cefsrc", GST_RANK_NONE, GST_TYPE_CEF_SRC);

static void gst_cef_src_set_property (GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);
static void gst_cef_src_get_property (GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);
static void gst_cef_src_finalize (GObject * object);

static gboolean gst_cef_src_start (GstBaseSrc * src);
static gboolean gst_cef_src_stop (GstBaseSrc * src);
static GstCaps *gst_cef_src_get_caps (GstBaseSrc * src, GstCaps * filter);
static GstFlowReturn gst_cef_src_create (GstPushSrc * src, GstBuffer ** buf);


static void
gst_cef_src_class_init (GstCefSrcClass * klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GstElementClass *gstelement_class = GST_ELEMENT_CLASS (klass);
  GstBaseSrcClass *gstbasesrc_class = GST_BASE_SRC_CLASS (klass);
  GstPushSrcClass *gstpushsrc_class = GST_PUSH_SRC_CLASS (klass);

  gobject_class->set_property = gst_cef_src_set_property;
  gobject_class->get_property = gst_cef_src_get_property;
  gobject_class->finalize = gst_cef_src_finalize;

  g_object_class_install_property (gobject_class, PROP_URL,
      g_param_spec_string ("url", "URL", "URL to load",
          DEFAULT_URL, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property (gobject_class, PROP_WIDTH,
      g_param_spec_int ("width", "Width", "Width of the CEF view",
          1, G_MAXINT, DEFAULT_WIDTH, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property (gobject_class, PROP_HEIGHT,
      g_param_spec_int ("height", "Height", "Height of the CEF view",
          1, G_MAXINT, DEFAULT_HEIGHT, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property (gobject_class, PROP_FPS,
      g_param_spec_int ("fps", "FPS", "Frames per second",
          1, 120, DEFAULT_FPS, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property (gobject_class, PROP_TRANSPARENT,
      g_param_spec_boolean ("transparent", "Transparent", "Whether background is transparent",
          DEFAULT_TRANSPARENT, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  gst_element_class_set_static_metadata (gstelement_class,
      "CEF Source", "Source/Video", "Renders HTML using CEF", "Pranava");

  gst_element_class_add_static_pad_template (gstelement_class, &src_factory);

  gstbasesrc_class->start = GST_DEBUG_FUNCPTR(gst_cef_src_start);
  gstbasesrc_class->stop = GST_DEBUG_FUNCPTR(gst_cef_src_stop);
  gstbasesrc_class->get_caps = GST_DEBUG_FUNCPTR(gst_cef_src_get_caps);
  
  gstpushsrc_class->create = GST_DEBUG_FUNCPTR(gst_cef_src_create);

  GST_DEBUG_CATEGORY_INIT (gst_cef_src_debug, "cefsrc", 0, "CEF Source Element");
}

static void
gst_cef_src_init (GstCefSrc * src)
{
  src->url = g_strdup(DEFAULT_URL);
  src->width = DEFAULT_WIDTH;
  src->height = DEFAULT_HEIGHT;
  src->fps = DEFAULT_FPS;
  src->transparent = DEFAULT_TRANSPARENT;
  src->started = FALSE;
  src->n_frames = 0;
  
  gst_base_src_set_format (GST_BASE_SRC(src), GST_FORMAT_TIME);
  gst_base_src_set_live (GST_BASE_SRC(src), TRUE);
  gst_base_src_set_do_timestamp(GST_BASE_SRC(src), TRUE);
}

static void
gst_cef_src_finalize (GObject * object)
{
  GstCefSrc *src = GST_CEF_SRC (object);
  g_free(src->url);
  G_OBJECT_CLASS (parent_class)->finalize (object);
}

static void
gst_cef_src_set_property (GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  GstCefSrc *src = GST_CEF_SRC (object);
  switch (prop_id) {
    case PROP_URL:
      g_free(src->url);
      src->url = g_value_dup_string (value);
      break;
    case PROP_WIDTH:
      src->width = g_value_get_int (value);
      break;
    case PROP_HEIGHT:
      src->height = g_value_get_int (value);
      break;
    case PROP_FPS:
      src->fps = g_value_get_int (value);
      break;
    case PROP_TRANSPARENT:
      src->transparent = g_value_get_boolean (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static void
gst_cef_src_get_property (GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  GstCefSrc *src = GST_CEF_SRC (object);
  switch (prop_id) {
    case PROP_URL:
      g_value_set_string (value, src->url);
      break;
    case PROP_WIDTH:
      g_value_set_int (value, src->width);
      break;
    case PROP_HEIGHT:
      g_value_set_int (value, src->height);
      break;
    case PROP_FPS:
      g_value_set_int (value, src->fps);
      break;
    case PROP_TRANSPARENT:
      g_value_set_boolean (value, src->transparent);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static gboolean
gst_cef_src_start (GstBaseSrc * base_src)
{
  GstCefSrc *src = GST_CEF_SRC (base_src);
  
  src->frame_queue = new FrameQueue();
  
  CefRefPtr<CefHandler> handler = CefManager::CreateOffScreenBrowser(
      (FrameQueue*)src->frame_queue, 
      src->url, 
      src->width, 
      src->height
  );
  
  CefRefPtr<CefHandler>* handler_ptr = new CefRefPtr<CefHandler>(handler);
  src->cef_handler = handler_ptr;
  
  src->started = TRUE;
  src->n_frames = 0;
  
  GST_INFO_OBJECT (src, "Started CEF source for %s", src->url);
  return TRUE;
}

static gboolean
gst_cef_src_stop (GstBaseSrc * base_src)
{
  GstCefSrc *src = GST_CEF_SRC (base_src);
  
  if (src->cef_handler) {
    CefRefPtr<CefHandler>* handler_ptr = (CefRefPtr<CefHandler>*)src->cef_handler;
    if (handler_ptr && *handler_ptr) {
      (*handler_ptr)->CloseBrowser();
    }
    delete handler_ptr;
    src->cef_handler = NULL;
  }
  
  if (src->frame_queue) {
    delete (FrameQueue*)src->frame_queue;
    src->frame_queue = NULL;
  }
  
  src->started = FALSE;
  return TRUE;
}

static GstCaps *
gst_cef_src_get_caps (GstBaseSrc * base_src, GstCaps * filter)
{
  GstCefSrc *src = GST_CEF_SRC (base_src);
  GstCaps *caps = gst_caps_new_simple ("video/x-raw",
      "format", G_TYPE_STRING, "BGRA",
      "width", G_TYPE_INT, src->width,
      "height", G_TYPE_INT, src->height,
      "framerate", GST_TYPE_FRACTION, src->fps, 1,
      NULL);
      
  if (filter) {
    GstCaps *intersect = gst_caps_intersect (caps, filter);
    gst_caps_unref (caps);
    caps = intersect;
  }
  
  return caps;
}

static GstFlowReturn
gst_cef_src_create (GstPushSrc * push_src, GstBuffer ** buf)
{
  GstCefSrc *src = GST_CEF_SRC (push_src);
  gsize size = src->width * src->height * 4;
  
  *buf = gst_buffer_new_allocate (NULL, size, NULL);
  if (!*buf) {
      return GST_FLOW_ERROR;
  }
  
  // Important: allow CEF message loop to process tasks like layout, rendering, etc.
  CefDoMessageLoopWork();
  
  FrameQueue* queue = (FrameQueue*)src->frame_queue;
  std::vector<uint8_t> frame_data;
  int w, h;
  
  bool has_frame = queue->PopFrame(frame_data, w, h, true);
  
  GstMapInfo map;
  if (gst_buffer_map (*buf, &map, GST_MAP_WRITE)) {
      if (has_frame && frame_data.size() == size && w == src->width && h == src->height) {
          memcpy (map.data, frame_data.data(), size);
      } else {
          // Fill transparent 
          memset (map.data, 0, size);
      }
      gst_buffer_unmap (*buf, &map);
  } else {
      gst_buffer_unref(*buf);
      return GST_FLOW_ERROR;
  }
  
  GST_BUFFER_PTS (*buf) = gst_util_uint64_scale (src->n_frames, GST_SECOND, src->fps);
  GST_BUFFER_DURATION (*buf) = gst_util_uint64_scale (1, GST_SECOND, src->fps);
  
  src->n_frames++;
  
  return GST_FLOW_OK;
}

// Plugin entry point
static gboolean
plugin_init (GstPlugin * plugin)
{
  return GST_ELEMENT_REGISTER (cefsrc, plugin);
}

GST_PLUGIN_DEFINE (
    GST_VERSION_MAJOR,
    GST_VERSION_MINOR,
    cefsrc,
    "CEF Source Plugin",
    plugin_init,
    "1.0",
    "LGPL",
    "GStreamer CEF",
    "https://gstreamer.freedesktop.org/"
)
