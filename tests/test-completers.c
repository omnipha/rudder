/*
 * Copyright © 2025 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "pos-config.h"

#include "pos-test-completer.h"

#include "pos-completer.h"
#include "pos-completer-pipe.h"
#ifdef POS_HAVE_FZF
# include "pos-completer-fzf.h"
#endif
#ifdef POS_HAVE_HUNSPELL
# include "pos-completer-hunspell.h"
#endif
#ifdef POS_HAVE_UIM
# include "pos-completer-uim.h"
#endif
#ifdef POS_HAVE_VARNAM
# include "pos-completer-varnam.h"
#endif

#include <gio/gio.h>
#include <glib.h>

#define test_simple_completer(t, n, d) G_STMT_START {     \
  PosCompleter *completer; \
  g_autoptr (GError) err = NULL; \
  completer = pos_completer_##t##_new (&err);    \
  g_assert_no_error (err); \
  pos_completer_assert_initial_state (completer, n, d); \
  g_assert_finalize_object (completer); \
} G_STMT_END


static void
test_completer_pipe (void)
{
  test_simple_completer (pipe, "pipe", NULL);
}


static void
test_completer_fzf (void)
{
#ifdef POS_HAVE_FZF
  test_simple_completer (fzf, "fzf", NULL);
# else
  g_test_skip ("fzf completer not available");
#endif
}


static void
test_completer_varnam (void)
{
#ifdef POS_HAVE_VARNAM
  g_autoptr (GError) err = NULL;
  PosCompleter *completer;

  completer = pos_completer_varnam_new (&err);
  if (!completer &&
      g_error_matches (err, POS_COMPLETER_ERROR, POS_COMPLETER_ERROR_ENGINE_INIT) &&
      err->message &&
      (strstr (err->message, "VST") != NULL ||
       strstr (err->message, "Couldn't find") != NULL ||
       strstr (err->message, "scheme") != NULL)) {
    g_test_skip (err->message);
    return;
  }
  g_assert_no_error (err);
  pos_completer_assert_initial_state (completer, NULL, "Malayalam");
  g_assert_finalize_object (completer);
#else
  g_test_skip ("Varnam completer not available");
#endif
}


int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/pos/completer/pipe", test_completer_pipe);
  g_test_add_func ("/pos/completer/fzf", test_completer_fzf);
  g_test_add_func ("/pos/completer/varnam", test_completer_varnam);

  return g_test_run ();
}
