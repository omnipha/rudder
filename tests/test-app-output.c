/*
 * Copyright (C) 2026 Omnipha Contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "pos-app.c"
#include "pos-logind-session.h"

#include "contrib/layersurface.h"

#include <glib.h>

static void
test_app_input_surface_gone_resets_state (void)
{
  g_autoptr (PosOskDbus) osk_dbus = NULL;
  g_autoptr (PosApp) app = NULL;
  GtkWidget *mock_surface;
  gboolean visible = TRUE;

  osk_dbus = pos_osk_dbus_new (G_BUS_NAME_OWNER_FLAGS_NONE);
  app = g_object_new (POS_TYPE_APP, NULL);
  g_assert_true (pos_app_setup_input_method (app, osk_dbus));

  mock_surface = phosh_layer_surface_new (NULL, NULL);
  g_assert_nonnull (mock_surface);
  app->input_surface = (PosInputSurface *) mock_surface;
  g_object_weak_ref (G_OBJECT (app->input_surface), on_input_surface_gone, app);

  g_object_set (osk_dbus, "visible", TRUE, NULL);
  g_object_get (osk_dbus, "visible", &visible, NULL);
  g_assert_true (visible);

  /* Mirrors layer_surface_closed() when the compositor removes an output */
  gtk_widget_destroy (mock_surface);

  g_assert_null (app->input_surface);
  g_object_get (osk_dbus, "visible", &visible, NULL);
  g_assert_false (visible);
}


static void
test_app_zero_outputs_disposes_input_surface (void)
{
  g_autoptr (PosOskDbus) osk_dbus = NULL;
  g_autoptr (PosApp) app = NULL;
  PosWayland *wayland;
  GtkWidget *mock_surface;
  gboolean visible = TRUE;

  osk_dbus = pos_osk_dbus_new (G_BUS_NAME_OWNER_FLAGS_NONE);
  app = g_object_new (POS_TYPE_APP, NULL);
  g_assert_true (pos_app_setup_input_method (app, osk_dbus));

  wayland = pos_wayland_get_default ();
  g_assert_nonnull (wayland);
  g_assert_cmpuint (pos_wayland_get_n_outputs (wayland), ==, 0);

  mock_surface = phosh_layer_surface_new (NULL, NULL);
  g_assert_nonnull (mock_surface);
  app->input_surface = (PosInputSurface *) mock_surface;
  g_object_weak_ref (G_OBJECT (app->input_surface), on_input_surface_gone, app);
  g_object_set (osk_dbus, "visible", TRUE, NULL);

  on_outputs_changed (app, NULL, wayland);

  g_assert_null (app->input_surface);
  g_object_get (osk_dbus, "visible", &visible, NULL);
  g_assert_false (visible);
}


static void
test_app_zero_output_guard (void)
{
  g_autoptr (PosOskDbus) osk_dbus = NULL;
  g_autoptr (PosApp) app = NULL;
  PosWayland *wayland;

  osk_dbus = pos_osk_dbus_new (G_BUS_NAME_OWNER_FLAGS_NONE);
  app = g_object_new (POS_TYPE_APP, NULL);
  g_assert_true (pos_app_setup_input_method (app, osk_dbus));

  wayland = pos_wayland_get_default ();
  g_assert_nonnull (wayland);
  g_assert_cmpuint (pos_wayland_get_n_outputs (wayland), ==, 0);

  maybe_create_input_surface (app);
  g_assert_null (app->input_surface);
}


static void
test_output_handles_null (void)
{
  g_autoptr (PosOutput) output = pos_output_new (NULL);

  g_assert_nonnull (output);
}


static void
test_logind_session_rapid_dispose (void)
{
  for (int i = 0; i < 30; i++) {
    PosLogindSession *session = pos_logind_session_new ();

    g_assert_nonnull (session);
    g_object_unref (session);
  }

  for (int i = 0; i < 100 || g_main_context_pending (NULL); i++)
    g_main_context_iteration (NULL, FALSE);
}


int
main (int argc, char *argv[])
{
  g_autoptr (GTestDBus) bus = NULL;
  int ret;

  gtk_test_init (&argc, &argv, NULL);
  pos_init ();

  bus = g_test_dbus_new (G_TEST_DBUS_NONE);
  g_test_dbus_up (bus);

  g_test_add_func ("/pos/app/input-surface-gone-resets-state",
                   test_app_input_surface_gone_resets_state);
  g_test_add_func ("/pos/app/zero-output-guard",
                   test_app_zero_output_guard);
  g_test_add_func ("/pos/app/zero-outputs-disposes-input-surface",
                   test_app_zero_outputs_disposes_input_surface);
  g_test_add_func ("/pos/output/null-wl-output",
                   test_output_handles_null);
  g_test_add_func ("/pos/logind-session/rapid-dispose",
                   test_logind_session_rapid_dispose);

  ret = g_test_run ();

  pos_uninit ();
  g_test_dbus_down (bus);
  return ret;
}
