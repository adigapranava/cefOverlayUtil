#ifndef __GST_CEF_SRC_H__
#define __GST_CEF_SRC_H__

#include <gst/gst.h>
#include <gst/base/gstpushsrc.h>

G_BEGIN_DECLS

#define GST_TYPE_CEF_SRC \
  (gst_cef_src_get_type())
#define GST_CEF_SRC(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_CEF_SRC,GstCefSrc))
#define GST_CEF_SRC_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_CEF_SRC,GstCefSrcClass))

typedef struct _GstCefSrc GstCefSrc;
typedef struct _GstCefSrcClass GstCefSrcClass;

struct _GstCefSrc {
  GstPushSrc parent;

  // Properties
  gchar *url;
  gint width;
  gint height;
  gint fps;
  gboolean transparent;

  // Internal state
  gpointer frame_queue;
  gpointer cef_handler;
  gboolean started;
  guint64 n_frames;
};

struct _GstCefSrcClass {
  GstPushSrcClass parent_class;
};

GType gst_cef_src_get_type (void);

// Required for GST_PLUGIN_DEFINE macro to find the element
GST_ELEMENT_REGISTER_DECLARE(cefsrc);

G_END_DECLS

#endif /* __GST_CEF_SRC_H__ */
