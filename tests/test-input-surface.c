/*
 * Copyright (C) 2026 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "pos-input-surface.c"

#include "pos-clipboard-manager.h"
#include "pos-completer-manager.h"

#include <glib.h>


static void
test_build_layout_name (void)
{
  g_autofree char *layout_name = build_ibus_layout_name (NULL, "ibus:ml:govarnam");

  g_assert_cmpstr (layout_name, ==, "ibus:ml");
}


static void
test_input_surface_visibility_and_guards (void)
{
  g_autoptr (PosInputMethod) im = NULL;
  g_autoptr (PosVirtualKeyboard) vk = NULL;
  g_autoptr (PosVkDriver) vk_driver = NULL;
  g_autoptr (PosCompleterManager) completer_manager = NULL;
  g_autoptr (PosClipboardManager) clipboard_manager = NULL;
  PosInputSurface *surface;

  im = g_object_new (POS_TYPE_INPUT_METHOD, NULL);
  vk = g_object_new (POS_TYPE_VIRTUAL_KEYBOARD, NULL);
  vk_driver = pos_vk_driver_new (vk);
  completer_manager = pos_completer_manager_new ();
  clipboard_manager = pos_clipboard_manager_new (NULL, NULL);

  surface = g_object_new (POS_TYPE_INPUT_SURFACE,
                          "min-height", POS_INPUT_SURFACE_DEFAULT_HEIGHT,
                          "height", POS_INPUT_SURFACE_DEFAULT_HEIGHT,
                          "input-method", im,
                          "keyboard-driver", vk_driver,
                          "completer-manager", completer_manager,
                          "clipboard-manager", clipboard_manager,
                          NULL);
  g_assert_nonnull (surface);

  /* Setting visible=FALSE while already unmapped must not start an animation timer */
  pos_input_surface_set_visible (surface, FALSE);
  g_assert_false (pos_input_surface_get_visible (surface));
  g_assert_cmpuint (surface->animation.id, ==, 0);
  g_assert_cmpuint (surface->animation.tick_id, ==, 0);

  /* Setting visible=TRUE must map immediately and track a single tick callback */
  pos_input_surface_set_visible (surface, TRUE);
  g_assert_true (pos_input_surface_get_visible (surface));
  g_assert_true (gtk_widget_get_visible (GTK_WIDGET (surface)));
  g_assert_cmpuint (surface->animation.id, !=, 0);
  g_assert_cmpuint (surface->animation.tick_id, !=, 0);

  /* Toggling visibility mid-animation must replace, not leak, tick and timeout sources */
  {
    guint first_tick_id = surface->animation.tick_id;
    guint first_timer_id = surface->animation.id;

    arm_animation_timeout (surface, POS_INPUT_SURFACE_ANIMATION_TIMEOUT_MS);
    g_assert_cmpuint (surface->animation.id, !=, 0);
    g_assert_cmpuint (surface->animation.id, !=, first_timer_id);

    pos_input_surface_set_visible (surface, FALSE);
    g_assert_cmpuint (surface->animation.tick_id, !=, 0);
    g_assert_cmpuint (surface->animation.tick_id, !=, first_tick_id);
  }

  /* Null layer_surface resize must be a safe no-op */
  phosh_layer_surface_set_size (PHOSH_LAYER_SURFACE (surface), 360, 200);

  /* Destroy before delayed_init (1 s) fires and ensure no timer UAF occurs */
  gtk_widget_destroy (GTK_WIDGET (surface));
}


int
main (int argc, char *argv[])
{
  int ret;

  gtk_test_init (&argc, &argv, NULL);

  pos_init ();

  g_test_add_func ("/pos/osk-input-surface/build-layout-name", test_build_layout_name);
  g_test_add_func ("/pos/osk-input-surface/visibility-and-guards",
                   test_input_surface_visibility_and_guards);

  ret = g_test_run ();

  pos_uninit ();
  return ret;
}
