/*
   Minimal GLib-compatible API for the OS/2 port of GNU Midnight Commander.

   This is an independent implementation of the part of the GLib 2 API which
   mc uses.  It is not GLib and contains no GLib code.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#ifndef MCOS2_GLIB_H
#define MCOS2_GLIB_H

#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <float.h>
#include <errno.h>
#include <sys/types.h>

/* the API level the callers may assume; everything newer comes from lib/glibcompat.c */
#define GLIB_MAJOR_VERSION 2
#define GLIB_MINOR_VERSION 48
#define GLIB_MICRO_VERSION 0
#define GLIB_CHECK_VERSION(a,b,c) \
    (GLIB_MAJOR_VERSION > (a) || (GLIB_MAJOR_VERSION == (a) && (GLIB_MINOR_VERSION > (b) || \
    (GLIB_MINOR_VERSION == (b) && GLIB_MICRO_VERSION >= (c)))))
extern const unsigned int glib_major_version, glib_minor_version, glib_micro_version;

typedef char gchar;
typedef unsigned char guchar;
typedef short gshort;
typedef unsigned short gushort;
typedef int gint;
typedef unsigned int guint;
typedef long glong;
typedef unsigned long gulong;
typedef int gboolean;
typedef void *gpointer;
typedef const void *gconstpointer;
typedef float gfloat;
typedef double gdouble;
typedef size_t gsize;
typedef int gssize;
typedef signed char gint8;
typedef unsigned char guint8;
typedef short gint16;
typedef unsigned short guint16;
typedef int gint32;
typedef unsigned int guint32;
typedef long long gint64;
typedef unsigned long long guint64;
typedef guint32 gunichar;
typedef guint16 gunichar2;
typedef guint32 GQuark;
typedef int GPid;

#ifndef FALSE
#define FALSE 0
#endif
#ifndef TRUE
#define TRUE 1
#endif

#undef MIN
#undef MAX
#undef ABS
#undef CLAMP
#define MIN(a,b) (((a) < (b)) ? (a) : (b))
#define MAX(a,b) (((a) > (b)) ? (a) : (b))
#define ABS(a) (((a) < 0) ? -(a) : (a))
#define CLAMP(x,lo,hi) (((x) > (hi)) ? (hi) : (((x) < (lo)) ? (lo) : (x)))

#define G_MAXINT INT_MAX
#define G_MAXUINT UINT_MAX
#define G_MAXSIZE ((gsize) -1)
#define G_USEC_PER_SEC 1000000
#define G_N_ELEMENTS(a) (sizeof (a) / sizeof ((a)[0]))
#define G_STRFUNC __func__
#define G_STMT_START do
#define G_STMT_END while (0)
#define G_BEGIN_DECLS
#define G_END_DECLS
#define G_DIR_SEPARATOR '/'
#define G_DIR_SEPARATOR_S "/"
#define G_SEARCHPATH_SEPARATOR ';'
#define G_SEARCHPATH_SEPARATOR_S ";"
#define G_GNUC_PRINTF(a,b)
#define G_GNUC_UNUSED
#define G_GNUC_NORETURN
#define G_LIKELY(x) (x)
#define G_UNLIKELY(x) (x)

#define GPOINTER_TO_INT(p) ((gint) (p))
#define GPOINTER_TO_UINT(p) ((guint) (p))
#define GPOINTER_TO_SIZE(p) ((gsize) (p))
#define GINT_TO_POINTER(i) ((gpointer) (gint) (i))
#define GUINT_TO_POINTER(i) ((gpointer) (guint) (i))
#define GSIZE_TO_POINTER(i) ((gpointer) (gsize) (i))

#define GUINT16_SWAP_LE_BE_CONSTANT(v) \
    ((guint16) ((guint16) ((guint16) (v) >> 8) | (guint16) ((guint16) (v) << 8)))
#define GUINT16_SWAP_LE_BE(v) GUINT16_SWAP_LE_BE_CONSTANT (v)
#define GUINT32_SWAP_LE_BE(v) \
    ((guint32) ((((guint32) (v) & 0xffU) << 24) | (((guint32) (v) & 0xff00U) << 8) | \
    (((guint32) (v) >> 8) & 0xff00U) | ((guint32) (v) >> 24)))
#define GUINT16_FROM_LE(v) ((guint16) (v))
#define GUINT32_FROM_LE(v) ((guint32) (v))
#define GUINT16_FROM_BE(v) GUINT16_SWAP_LE_BE (v)
#define GUINT32_FROM_BE(v) GUINT32_SWAP_LE_BE (v)
#define GUINT16_TO_LE(v) GUINT16_FROM_LE (v)
#define GUINT32_TO_LE(v) GUINT32_FROM_LE (v)
#define GUINT16_TO_BE(v) GUINT16_FROM_BE (v)
#define GUINT32_TO_BE(v) GUINT32_FROM_BE (v)

void g_assertion_failed (const char *file, int line, const char *expr);
#ifdef G_DISABLE_ASSERT
#define g_assert(e) ((void) 0)
#define g_assert_not_reached() ((void) 0)
#else
#define g_assert(e) ((e) ? (void) 0 : g_assertion_failed (__FILE__, __LINE__, #e))
#define g_assert_not_reached() g_assertion_failed (__FILE__, __LINE__, "not reached")
#endif
#define g_return_if_fail(e) do { if (!(e)) return; } while (0)
#define g_return_val_if_fail(e,v) do { if (!(e)) return (v); } while (0)

typedef void (*GDestroyNotify) (gpointer data);
typedef void (*GFunc) (gpointer data, gpointer user_data);
typedef gint (*GCompareFunc) (gconstpointer a, gconstpointer b);
typedef gint (*GCompareDataFunc) (gconstpointer a, gconstpointer b, gpointer user_data);
typedef gboolean (*GEqualFunc) (gconstpointer a, gconstpointer b);
typedef guint (*GHashFunc) (gconstpointer key);
typedef void (*GHFunc) (gpointer key, gpointer value, gpointer user_data);
typedef gboolean (*GHRFunc) (gpointer key, gpointer value, gpointer user_data);
typedef gboolean (*GTraverseFunc) (gpointer key, gpointer value, gpointer data);
typedef gpointer (*GCopyFunc) (gconstpointer src, gpointer data);

/* ---- memory ---- */
gpointer g_malloc (gsize n);
gpointer g_malloc0 (gsize n);
gpointer g_realloc (gpointer p, gsize n);
gpointer g_try_malloc (gsize n);
gpointer g_try_malloc0 (gsize n);
gpointer g_try_realloc (gpointer p, gsize n);
void g_free (gpointer p);
gpointer g_memdup (gconstpointer p, guint n);
gpointer g_memdup2 (gconstpointer p, gsize n);
#define g_new(t,n) ((t *) g_malloc (sizeof (t) * (gsize) (n)))
#define g_new0(t,n) ((t *) g_malloc0 (sizeof (t) * (gsize) (n)))
#define g_renew(t,p,n) ((t *) g_realloc ((p), sizeof (t) * (gsize) (n)))
#define g_try_new(t,n) ((t *) g_try_malloc (sizeof (t) * (gsize) (n)))
#define g_try_new0(t,n) ((t *) g_try_malloc0 (sizeof (t) * (gsize) (n)))
#define g_try_renew(t,p,n) ((t *) g_try_realloc ((p), sizeof (t) * (gsize) (n)))
#define g_slice_new(t) g_new (t, 1)
#define g_slice_new0(t) g_new0 (t, 1)
#define g_slice_free(t,p) g_free (p)

/* ---- errors ---- */
typedef struct
{
    GQuark domain;
    gint code;
    gchar *message;
} GError;
GQuark g_quark_from_static_string (const gchar *s);
const gchar *g_intern_string (const gchar *s);
GError *g_error_new (GQuark domain, gint code, const gchar *fmt, ...);
GError *g_error_new_valist (GQuark domain, gint code, const gchar *fmt, va_list ap);
void g_error_free (GError *e);
void g_clear_error (GError **e);
GError *g_error_copy (const GError *e);
void g_set_error (GError **e, GQuark domain, gint code, const gchar *fmt, ...);
void g_propagate_error (GError **dest, GError *src);

/* ---- strings ---- */
gchar *g_strdup (const gchar *s);
gchar *g_strndup (const gchar *s, gsize n);
gchar *g_strnfill (gsize n, gchar c);
gchar *g_strdup_printf (const gchar *fmt, ...);
gchar *g_strdup_vprintf (const gchar *fmt, va_list ap);
gint g_snprintf (gchar *buf, gulong n, const gchar *fmt, ...);
gint g_vsnprintf (gchar *buf, gulong n, const gchar *fmt, va_list ap);
gchar *g_strconcat (const gchar *s, ...);
gchar *g_strjoinv (const gchar *sep, gchar **v);
gsize g_strlcpy (gchar *d, const gchar *s, gsize n);
gchar **g_strsplit (const gchar *s, const gchar *delim, gint max);
gchar **g_strsplit_set (const gchar *s, const gchar *delims, gint max);
void g_strfreev (gchar **v);
gchar **g_strdupv (gchar **v);
guint g_strv_length (gchar **v);
gchar *g_strchug (gchar *s);
gchar *g_strchomp (gchar *s);
#define g_strstrip(s) g_strchomp (g_strchug (s))
gchar *g_strstr_len (const gchar *h, gssize len, const gchar *n);
gchar *g_strrstr (const gchar *h, const gchar *n);
gchar *g_strrstr_len (const gchar *h, gssize len, const gchar *n);
gboolean g_str_has_prefix (const gchar *s, const gchar *p);
gboolean g_str_has_suffix (const gchar *s, const gchar *p);
const gchar *g_strerror (gint e);
gint g_strcmp0 (const gchar *a, const gchar *b);
gboolean g_ascii_isalnum (int c);
gboolean g_ascii_isalpha (int c);
gboolean g_ascii_iscntrl (int c);
gboolean g_ascii_isdigit (int c);
gboolean g_ascii_isgraph (int c);
gboolean g_ascii_islower (int c);
gboolean g_ascii_isprint (int c);
gboolean g_ascii_ispunct (int c);
gboolean g_ascii_isspace (int c);
gboolean g_ascii_isupper (int c);
gboolean g_ascii_isxdigit (int c);
gchar g_ascii_tolower (gchar c);
gchar g_ascii_toupper (gchar c);
gint g_ascii_digit_value (gchar c);
gint g_ascii_xdigit_value (gchar c);
gint g_ascii_strcasecmp (const gchar *a, const gchar *b);
gint g_ascii_strncasecmp (const gchar *a, const gchar *b, gsize n);
gchar *g_ascii_strdown (const gchar *s, gssize len);
gchar *g_ascii_strup (const gchar *s, gssize len);
gint64 g_ascii_strtoll (const gchar *s, gchar **end, guint base);
guint64 g_ascii_strtoull (const gchar *s, gchar **end, guint base);

typedef struct
{
    gchar *str;
    gsize len;
    gsize allocated_len;
} GString;
GString *g_string_new (const gchar *s);
GString *g_string_new_len (const gchar *s, gssize len);
GString *g_string_sized_new (gsize n);
gchar *g_string_free (GString *s, gboolean free_segment);
GString *g_string_assign (GString *s, const gchar *v);
GString *g_string_truncate (GString *s, gsize len);
GString *g_string_set_size (GString *s, gsize len);
GString *g_string_insert_len (GString *s, gssize pos, const gchar *v, gssize len);
GString *g_string_insert (GString *s, gssize pos, const gchar *v);
GString *g_string_insert_c (GString *s, gssize pos, gchar c);
GString *g_string_append (GString *s, const gchar *v);
GString *g_string_append_len (GString *s, const gchar *v, gssize len);
GString *g_string_append_c (GString *s, gchar c);
GString *g_string_append_unichar (GString *s, gunichar c);
GString *g_string_prepend (GString *s, const gchar *v);
GString *g_string_prepend_c (GString *s, gchar c);
GString *g_string_prepend_len (GString *s, const gchar *v, gssize len);
GString *g_string_overwrite_len (GString *s, gsize pos, const gchar *v, gssize len);
GString *g_string_erase (GString *s, gssize pos, gssize len);
gboolean g_string_equal (const GString *a, const GString *b);
void g_string_printf (GString *s, const gchar *fmt, ...);
void g_string_vprintf (GString *s, const gchar *fmt, va_list ap);
void g_string_append_printf (GString *s, const gchar *fmt, ...);
void g_string_append_vprintf (GString *s, const gchar *fmt, va_list ap);

/* ---- arrays ---- */
typedef struct
{
    gchar *data;
    guint len;
} GArray;
GArray *g_array_new (gboolean zero_term, gboolean clear, guint elt);
GArray *g_array_sized_new (gboolean zero_term, gboolean clear, guint elt, guint n);
gchar *g_array_free (GArray *a, gboolean free_segment);
GArray *g_array_append_vals (GArray *a, gconstpointer v, guint n);
GArray *g_array_insert_vals (GArray *a, guint pos, gconstpointer v, guint n);
GArray *g_array_set_size (GArray *a, guint n);
GArray *g_array_remove_index (GArray *a, guint i);
void g_array_set_clear_func (GArray *a, GDestroyNotify f);
void g_array_sort (GArray *a, GCompareFunc f);
#define g_array_append_val(a,v) g_array_append_vals (a, &(v), 1)
#define g_array_prepend_val(a,v) g_array_insert_vals (a, 0, &(v), 1)
#define g_array_insert_val(a,i,v) g_array_insert_vals (a, i, &(v), 1)
#define g_array_index(a,t,i) (((t *) (void *) (a)->data)[i])

typedef struct
{
    gpointer *pdata;
    guint len;
} GPtrArray;
GPtrArray *g_ptr_array_new (void);
GPtrArray *g_ptr_array_sized_new (guint n);
GPtrArray *g_ptr_array_new_with_free_func (GDestroyNotify f);
GPtrArray *g_ptr_array_new_full (guint n, GDestroyNotify f);
gpointer *g_ptr_array_free (GPtrArray *a, gboolean free_seg);
void g_ptr_array_add (GPtrArray *a, gpointer p);
void g_ptr_array_insert (GPtrArray *a, gint i, gpointer p);
gpointer g_ptr_array_remove_index (GPtrArray *a, guint i);
gboolean g_ptr_array_remove (GPtrArray *a, gpointer p);
void g_ptr_array_set_size (GPtrArray *a, gint n);
void g_ptr_array_sort (GPtrArray *a, GCompareFunc f);
void g_ptr_array_foreach (GPtrArray *a, GFunc f, gpointer u);
#define g_ptr_array_index(a,i) ((a)->pdata[i])

/* ---- lists ---- */
typedef struct GList_
{
    gpointer data;
    struct GList_ *next;
    struct GList_ *prev;
} GList;
#define g_list_next(l) ((l) != NULL ? ((GList *) (l))->next : NULL)
#define g_list_previous(l) ((l) != NULL ? ((GList *) (l))->prev : NULL)
GList *g_list_append (GList *l, gpointer d);
GList *g_list_prepend (GList *l, gpointer d);
GList *g_list_insert (GList *l, gpointer d, gint pos);
GList *g_list_insert_before (GList *l, GList *sib, gpointer d);
GList *g_list_insert_sorted (GList *l, gpointer d, GCompareFunc f);
GList *g_list_concat (GList *a, GList *b);
GList *g_list_remove (GList *l, gconstpointer d);
GList *g_list_remove_link (GList *l, GList *link);
GList *g_list_delete_link (GList *l, GList *link);
GList *g_list_reverse (GList *l);
GList *g_list_copy (GList *l);
GList *g_list_nth (GList *l, guint n);
gpointer g_list_nth_data (GList *l, guint n);
GList *g_list_find (GList *l, gconstpointer d);
GList *g_list_find_custom (GList *l, gconstpointer d, GCompareFunc f);
gint g_list_position (GList *l, GList *link);
gint g_list_index (GList *l, gconstpointer d);
GList *g_list_last (GList *l);
GList *g_list_first (GList *l);
guint g_list_length (GList *l);
void g_list_foreach (GList *l, GFunc f, gpointer u);
GList *g_list_sort (GList *l, GCompareFunc f);
void g_list_free (GList *l);
void g_list_free_1 (GList *l);
void g_list_free_full (GList *l, GDestroyNotify f);

typedef struct GSList_
{
    gpointer data;
    struct GSList_ *next;
} GSList;
#define g_slist_next(l) ((l) != NULL ? ((GSList *) (l))->next : NULL)
GSList *g_slist_append (GSList *l, gpointer d);
GSList *g_slist_prepend (GSList *l, gpointer d);
GSList *g_slist_insert_sorted (GSList *l, gpointer d, GCompareFunc f);
GSList *g_slist_concat (GSList *a, GSList *b);
GSList *g_slist_remove (GSList *l, gconstpointer d);
GSList *g_slist_remove_all (GSList *l, gconstpointer d);
GSList *g_slist_remove_link (GSList *l, GSList *link);
GSList *g_slist_delete_link (GSList *l, GSList *link);
GSList *g_slist_reverse (GSList *l);
GSList *g_slist_nth (GSList *l, guint n);
gpointer g_slist_nth_data (GSList *l, guint n);
GSList *g_slist_find (GSList *l, gconstpointer d);
GSList *g_slist_find_custom (GSList *l, gconstpointer d, GCompareFunc f);
GSList *g_slist_last (GSList *l);
guint g_slist_length (GSList *l);
void g_slist_foreach (GSList *l, GFunc f, gpointer u);
GSList *g_slist_sort (GSList *l, GCompareFunc f);
void g_slist_free (GSList *l);
void g_slist_free_1 (GSList *l);
void g_slist_free_full (GSList *l, GDestroyNotify f);

typedef struct
{
    GList *head;
    GList *tail;
    guint length;
} GQueue;
#define G_QUEUE_INIT { NULL, NULL, 0 }
GQueue *g_queue_new (void);
void g_queue_init (GQueue *q);
void g_queue_free (GQueue *q);
void g_queue_free_full (GQueue *q, GDestroyNotify f);
void g_queue_clear (GQueue *q);
gboolean g_queue_is_empty (GQueue *q);
guint g_queue_get_length (GQueue *q);
void g_queue_reverse (GQueue *q);
void g_queue_foreach (GQueue *q, GFunc f, gpointer u);
GList *g_queue_find (GQueue *q, gconstpointer d);
GList *g_queue_find_custom (GQueue *q, gconstpointer d, GCompareFunc f);
void g_queue_push_head (GQueue *q, gpointer d);
void g_queue_push_tail (GQueue *q, gpointer d);
void g_queue_push_tail_link (GQueue *q, GList *l);
void g_queue_push_head_link (GQueue *q, GList *l);
gpointer g_queue_pop_head (GQueue *q);
gpointer g_queue_pop_tail (GQueue *q);
gpointer g_queue_peek_head (GQueue *q);
gpointer g_queue_peek_tail (GQueue *q);
GList *g_queue_peek_head_link (GQueue *q);
GList *g_queue_peek_tail_link (GQueue *q);
GList *g_queue_peek_nth_link (GQueue *q, guint n);
gpointer g_queue_peek_nth (GQueue *q, guint n);
gboolean g_queue_remove (GQueue *q, gconstpointer d);
void g_queue_unlink (GQueue *q, GList *l);
void g_queue_delete_link (GQueue *q, GList *l);
void g_queue_insert_before (GQueue *q, GList *sib, gpointer d);
void g_queue_insert_after (GQueue *q, GList *sib, gpointer d);
void g_queue_insert_sorted (GQueue *q, gpointer d, GCompareDataFunc f, gpointer u);

/* ---- hash table and tree ---- */
typedef struct GHashTable_ GHashTable;
guint g_str_hash (gconstpointer p);
gboolean g_str_equal (gconstpointer a, gconstpointer b);
guint g_direct_hash (gconstpointer p);
gboolean g_direct_equal (gconstpointer a, gconstpointer b);
guint g_int_hash (gconstpointer p);
gboolean g_int_equal (gconstpointer a, gconstpointer b);
GHashTable *g_hash_table_new (GHashFunc h, GEqualFunc e);
GHashTable *g_hash_table_new_full (GHashFunc h, GEqualFunc e, GDestroyNotify kf, GDestroyNotify vf);
void g_hash_table_destroy (GHashTable *t);
gboolean g_hash_table_insert (GHashTable *t, gpointer k, gpointer v);
gboolean g_hash_table_replace (GHashTable *t, gpointer k, gpointer v);
gpointer g_hash_table_lookup (GHashTable *t, gconstpointer k);
gboolean g_hash_table_remove (GHashTable *t, gconstpointer k);
void g_hash_table_remove_all (GHashTable *t);
guint g_hash_table_size (GHashTable *t);
void g_hash_table_foreach (GHashTable *t, GHFunc f, gpointer u);
guint g_hash_table_foreach_remove (GHashTable *t, GHRFunc f, gpointer u);
gpointer g_hash_table_find (GHashTable *t, GHRFunc f, gpointer u);

typedef struct GTree_ GTree;
GTree *g_tree_new (GCompareFunc f);
GTree *g_tree_new_full (GCompareDataFunc f, gpointer u, GDestroyNotify kf, GDestroyNotify vf);
void g_tree_destroy (GTree *t);
void g_tree_insert (GTree *t, gpointer k, gpointer v);
gpointer g_tree_lookup (GTree *t, gconstpointer k);
gboolean g_tree_remove (GTree *t, gconstpointer k);
void g_tree_foreach (GTree *t, GTraverseFunc f, gpointer u);

/* ---- UTF-8 and characters ---- */
typedef enum
{
    G_UNICODE_CONTROL, G_UNICODE_FORMAT, G_UNICODE_UNASSIGNED, G_UNICODE_PRIVATE_USE,
    G_UNICODE_SURROGATE, G_UNICODE_LOWERCASE_LETTER, G_UNICODE_MODIFIER_LETTER,
    G_UNICODE_OTHER_LETTER, G_UNICODE_TITLECASE_LETTER, G_UNICODE_UPPERCASE_LETTER,
    G_UNICODE_SPACING_MARK, G_UNICODE_ENCLOSING_MARK, G_UNICODE_NON_SPACING_MARK,
    G_UNICODE_DECIMAL_NUMBER, G_UNICODE_LETTER_NUMBER, G_UNICODE_OTHER_NUMBER,
    G_UNICODE_CONNECT_PUNCTUATION, G_UNICODE_DASH_PUNCTUATION, G_UNICODE_CLOSE_PUNCTUATION,
    G_UNICODE_FINAL_PUNCTUATION, G_UNICODE_INITIAL_PUNCTUATION, G_UNICODE_OTHER_PUNCTUATION,
    G_UNICODE_OPEN_PUNCTUATION, G_UNICODE_CURRENCY_SYMBOL, G_UNICODE_MODIFIER_SYMBOL,
    G_UNICODE_MATH_SYMBOL, G_UNICODE_OTHER_SYMBOL, G_UNICODE_LINE_SEPARATOR,
    G_UNICODE_PARAGRAPH_SEPARATOR, G_UNICODE_SPACE_SEPARATOR
} GUnicodeType;
typedef enum
{
    G_NORMALIZE_DEFAULT, G_NORMALIZE_DEFAULT_COMPOSE, G_NORMALIZE_ALL, G_NORMALIZE_ALL_COMPOSE
} GNormalizeMode;
extern const gchar *const g_utf8_skip;
#define g_utf8_next_char(p) ((char *) ((p) + g_utf8_skip[*(const guchar *) (p)]))
gunichar g_utf8_get_char (const gchar *p);
gunichar g_utf8_get_char_validated (const gchar *p, gssize len);
gboolean g_utf8_validate (const gchar *s, gssize len, const gchar **end);
glong g_utf8_strlen (const gchar *s, gssize len);
gchar *g_utf8_offset_to_pointer (const gchar *s, glong off);
gchar *g_utf8_prev_char (const gchar *p);
gchar *g_utf8_find_prev_char (const gchar *s, const gchar *p);
gchar *g_utf8_normalize (const gchar *s, gssize len, GNormalizeMode m);
gchar *g_utf8_casefold (const gchar *s, gssize len);
gchar *g_utf8_collate_key (const gchar *s, gssize len);
gint g_unichar_to_utf8 (gunichar c, gchar *out);
GUnicodeType g_unichar_type (gunichar c);
gboolean g_unichar_isprint (gunichar c);
gboolean g_unichar_isalnum (gunichar c);
gboolean g_unichar_isalpha (gunichar c);
gboolean g_unichar_isdigit (gunichar c);
gboolean g_unichar_isspace (gunichar c);
gboolean g_unichar_ispunct (gunichar c);
gboolean g_unichar_ismark (gunichar c);
gboolean g_unichar_iswide (gunichar c);
gboolean g_unichar_iszerowidth (gunichar c);
gunichar g_unichar_toupper (gunichar c);
gunichar g_unichar_tolower (gunichar c);

/* ---- character set conversion ---- */
typedef struct GIConv_ *GIConv;
typedef enum
{
    G_CONVERT_ERROR_NO_CONVERSION, G_CONVERT_ERROR_ILLEGAL_SEQUENCE, G_CONVERT_ERROR_FAILED,
    G_CONVERT_ERROR_PARTIAL_INPUT, G_CONVERT_ERROR_BAD_URI, G_CONVERT_ERROR_NOT_ABSOLUTE_PATH
} GConvertError;
#define G_CONVERT_ERROR g_quark_from_static_string ("g_convert_error")
GIConv g_iconv_open (const gchar *to, const gchar *from);
gsize g_iconv (GIConv c, gchar **in, gsize *inleft, gchar **out, gsize *outleft);
gint g_iconv_close (GIConv c);
gchar *g_convert_with_iconv (const gchar *s, gssize len, GIConv c, gsize *nread, gsize *nwritten,
                             GError **err);
gchar *g_locale_from_utf8 (const gchar *s, gssize len, gsize *nread, gsize *nwritten, GError **err);

/* ---- regular expressions ---- */
typedef enum
{
    G_REGEX_CASELESS = 1 << 0, G_REGEX_MULTILINE = 1 << 1, G_REGEX_DOTALL = 1 << 2,
    G_REGEX_EXTENDED = 1 << 3, G_REGEX_ANCHORED = 1 << 4, G_REGEX_UNGREEDY = 1 << 9,
    G_REGEX_RAW = 1 << 11, G_REGEX_OPTIMIZE = 1 << 13
} GRegexCompileFlags;
typedef enum
{
    G_REGEX_MATCH_ANCHORED = 1 << 4, G_REGEX_MATCH_NEWLINE_ANY = 1 << 22
} GRegexMatchFlags;
typedef struct GRegex_ GRegex;
typedef struct GMatchInfo_ GMatchInfo;
GRegex *g_regex_new (const gchar *pat, GRegexCompileFlags cf, GRegexMatchFlags mf, GError **err);
void g_regex_unref (GRegex *r);
GRegexCompileFlags g_regex_get_compile_flags (const GRegex *r);
gboolean g_regex_match_full (const GRegex *r, const gchar *s, gssize len, gint start,
                             GRegexMatchFlags mf, GMatchInfo **mi, GError **err);
gint g_match_info_get_match_count (const GMatchInfo *m);
gboolean g_match_info_fetch_pos (const GMatchInfo *m, gint n, gint *start, gint *end);
void g_match_info_free (GMatchInfo *m);

/* ---- key files ---- */
typedef enum
{
    G_KEY_FILE_NONE = 0, G_KEY_FILE_KEEP_COMMENTS = 1, G_KEY_FILE_KEEP_TRANSLATIONS = 2
} GKeyFileFlags;
typedef struct GKeyFile_ GKeyFile;
GKeyFile *g_key_file_new (void);
void g_key_file_free (GKeyFile *k);
gboolean g_key_file_load_from_file (GKeyFile *k, const gchar *name, GKeyFileFlags f, GError **err);
gboolean g_key_file_load_from_data (GKeyFile *k, const gchar *data, gsize len, GKeyFileFlags f,
                                    GError **err);
gchar *g_key_file_to_data (GKeyFile *k, gsize *len, GError **err);
gchar **g_key_file_get_groups (GKeyFile *k, gsize *n);
gchar **g_key_file_get_keys (GKeyFile *k, const gchar *g, gsize *n, GError **err);
gboolean g_key_file_has_group (GKeyFile *k, const gchar *g);
gboolean g_key_file_has_key (GKeyFile *k, const gchar *g, const gchar *key, GError **err);
gchar *g_key_file_get_value (GKeyFile *k, const gchar *g, const gchar *key, GError **err);
void g_key_file_set_value (GKeyFile *k, const gchar *g, const gchar *key, const gchar *v);
gchar *g_key_file_get_string (GKeyFile *k, const gchar *g, const gchar *key, GError **err);
void g_key_file_set_string (GKeyFile *k, const gchar *g, const gchar *key, const gchar *v);
gboolean g_key_file_get_boolean (GKeyFile *k, const gchar *g, const gchar *key, GError **err);
void g_key_file_set_boolean (GKeyFile *k, const gchar *g, const gchar *key, gboolean v);
gint g_key_file_get_integer (GKeyFile *k, const gchar *g, const gchar *key, GError **err);
void g_key_file_set_integer (GKeyFile *k, const gchar *g, const gchar *key, gint v);
gchar **g_key_file_get_string_list (GKeyFile *k, const gchar *g, const gchar *key, gsize *n,
                                    GError **err);
void g_key_file_set_string_list (GKeyFile *k, const gchar *g, const gchar *key,
                                 const gchar *const v[], gsize n);
gboolean *g_key_file_get_boolean_list (GKeyFile *k, const gchar *g, const gchar *key, gsize *n,
                                       GError **err);
void g_key_file_set_boolean_list (GKeyFile *k, const gchar *g, const gchar *key, gboolean v[],
                                  gsize n);
gint *g_key_file_get_integer_list (GKeyFile *k, const gchar *g, const gchar *key, gsize *n,
                                   GError **err);
void g_key_file_set_integer_list (GKeyFile *k, const gchar *g, const gchar *key, gint v[], gsize n);
gboolean g_key_file_remove_key (GKeyFile *k, const gchar *g, const gchar *key, GError **err);
gboolean g_key_file_remove_group (GKeyFile *k, const gchar *g, GError **err);

/* ---- command line options ---- */
typedef enum
{
    G_OPTION_FLAG_NONE = 0, G_OPTION_FLAG_HIDDEN = 1, G_OPTION_FLAG_IN_MAIN = 2,
    G_OPTION_FLAG_REVERSE = 4, G_OPTION_FLAG_NO_ARG = 8, G_OPTION_FLAG_FILENAME = 16,
    G_OPTION_FLAG_OPTIONAL_ARG = 32, G_OPTION_FLAG_NOALIAS = 64
} GOptionFlags;
typedef enum
{
    G_OPTION_ARG_NONE, G_OPTION_ARG_STRING, G_OPTION_ARG_INT, G_OPTION_ARG_CALLBACK,
    G_OPTION_ARG_FILENAME, G_OPTION_ARG_STRING_ARRAY, G_OPTION_ARG_FILENAME_ARRAY
} GOptionArg;
typedef struct
{
    const gchar *long_name;
    gchar short_name;
    gint flags;
    GOptionArg arg;
    gpointer arg_data;
    const gchar *description;
    const gchar *arg_description;
} GOptionEntry;
#define G_OPTION_REMAINING ""
#define G_OPTION_ERROR g_quark_from_static_string ("g-option-context-error-quark")
typedef gboolean (*GOptionArgFunc) (const gchar *name, const gchar *value, gpointer data,
                                    GError **err);
typedef struct GOptionGroup_ GOptionGroup;
typedef struct GOptionContext_ GOptionContext;
GOptionContext *g_option_context_new (const gchar *params);
void g_option_context_free (GOptionContext *c);
void g_option_context_set_summary (GOptionContext *c, const gchar *s);
void g_option_context_set_description (GOptionContext *c, const gchar *s);
void g_option_context_set_ignore_unknown_options (GOptionContext *c, gboolean v);
void g_option_context_set_main_group (GOptionContext *c, GOptionGroup *g);
void g_option_context_add_group (GOptionContext *c, GOptionGroup *g);
gboolean g_option_context_parse (GOptionContext *c, gint *argc, gchar ***argv, GError **err);
gchar *g_option_context_get_help (GOptionContext *c, gboolean main_help, GOptionGroup *g);
GOptionGroup *g_option_group_new (const gchar *name, const gchar *desc, const gchar *help,
                                  gpointer u, GDestroyNotify d);
void g_option_group_add_entries (GOptionGroup *g, const GOptionEntry *e);
void g_option_group_set_translation_domain (GOptionGroup *g, const gchar *d);

/* ---- files, environment, time, processes ---- */
typedef enum
{
    G_FILE_TEST_IS_REGULAR = 1, G_FILE_TEST_IS_SYMLINK = 2, G_FILE_TEST_IS_DIR = 4,
    G_FILE_TEST_IS_EXECUTABLE = 8, G_FILE_TEST_EXISTS = 16
} GFileTest;
typedef struct GDir_ GDir;
GDir *g_dir_open (const gchar *path, guint flags, GError **err);
const gchar *g_dir_read_name (GDir *d);
void g_dir_close (GDir *d);
gboolean g_file_test (const gchar *name, GFileTest t);
gboolean g_file_get_contents (const gchar *name, gchar **data, gsize *len, GError **err);
gboolean g_file_set_contents (const gchar *name, const gchar *data, gssize len, GError **err);
gint g_mkdir_with_parents (const gchar *path, gint mode);
gint g_mkstemp (gchar *tmpl);
gchar *g_mkdtemp (gchar *tmpl);
gchar *g_build_filename (const gchar *first, ...);
gchar *g_build_path (const gchar *sep, const gchar *first, ...);
gchar *g_path_get_basename (const gchar *p);
gchar *g_path_get_dirname (const gchar *p);
gboolean g_path_is_absolute (const gchar *p);
const gchar *g_path_skip_root (const gchar *p);
gchar *g_get_current_dir (void);
const gchar *g_get_home_dir (void);
const gchar *g_get_tmp_dir (void);
const gchar *g_get_user_name (void);
const gchar *g_get_host_name (void);
const gchar *g_get_user_config_dir (void);
const gchar *g_get_user_data_dir (void);
const gchar *g_get_user_cache_dir (void);
const gchar *g_getenv (const gchar *n);
gboolean g_setenv (const gchar *n, const gchar *v, gboolean overwrite);
void g_unsetenv (const gchar *n);
gint64 g_get_monotonic_time (void);
gint64 g_get_real_time (void);
gchar *g_shell_quote (const gchar *s);
gboolean g_shell_parse_argv (const gchar *cmd, gint *argc, gchar ***argv, GError **err);
gchar *g_uri_escape_string (const gchar *s, const gchar *allowed, gboolean utf8);

#endif /* MCOS2_GLIB_H */
