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


static void
test_input_surface_vk_paste (void)
{
  g_autoptr (PosInputMethod) im = NULL;
  g_autoptr (PosVirtualKeyboard) vk = NULL;
  g_autoptr (PosVkDriver) vk_driver = NULL;
  g_autoptr (PosCompleterManager) completer_manager = NULL;
  g_autoptr (PosClipboardManager) clipboard_manager = NULL;
  g_autoptr (GString) long_text = g_string_new (NULL);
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
  g_assert_false (pos_input_method_get_active (surface->input_method));

  /* Empty clipboard action must be a safe no-op */
  g_action_group_activate_action (G_ACTION_GROUP (surface->action_map), "clipboard-paste", NULL);
  g_assert_cmpuint (surface->keymap_delayed_id, ==, 0);

  /* Unsupported control characters only must not arm keymap restore */
  send_string_via_vk (surface, "\x01\x7f");
  g_assert_cmpuint (surface->keymap_delayed_id, ==, 0);

  /* Repeated ASCII, newlines, tabs, and multi-byte UTF-8 / emoji */
  send_string_via_vk (surface, "Hello, hello!\r\nLine\t2 😀👍");
  g_assert_cmpuint (surface->keymap_delayed_id, !=, 0);

  /* More than POS_VK_OVERLAY_MAX_SYMBOLS distinct codepoints must queue a second batch */
  for (gunichar ch = 0x0100; ch < 0x0100 + POS_VK_OVERLAY_MAX_SYMBOLS + 40; ch++)
    g_string_append_unichar (long_text, ch);
  send_string_via_vk (surface, long_text->str);
  g_assert_cmpuint (surface->keymap_delayed_id, !=, 0);
  g_assert_nonnull (surface->vk_batches);
  g_assert_cmpuint (surface->vk_batches->len, ==, 1);

  /* Draining queued batch via on_keymap_delayed must re-arm restore timer */
  on_keymap_delayed (surface);
  g_assert_cmpuint (surface->vk_batches->len, ==, 0);
  g_assert_cmpuint (surface->keymap_delayed_id, !=, 0);

  /* Direct text submission helper in vk-driver mode must succeed without warnings */
  submit_text (surface, "VK\npaste\ttest");
  g_assert_cmpuint (surface->keymap_delayed_id, !=, 0);

  gtk_widget_destroy (GTK_WIDGET (surface));
}


static void
test_completion_bar_mode_button_visibility (void)
{
  g_autoptr (PosInputMethod) im = NULL;
  g_autoptr (PosVirtualKeyboard) vk = NULL;
  g_autoptr (PosVkDriver) vk_driver = NULL;
  g_autoptr (PosCompleterManager) completer_manager = NULL;
  g_autoptr (PosClipboardManager) clipboard_manager = NULL;
  g_autoptr (GMenu) menu = NULL;
  g_autoptr (GList) children = NULL;
  PosInputSurface *surface;
  PosCompletionBar *bar;
  GtkWidget *mode_button;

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

  bar = POS_COMPLETION_BAR (surface->completion_bar);
  children = gtk_container_get_children (GTK_CONTAINER (bar));
  mode_button = GTK_WIDGET (g_list_last (children)->data);
  g_assert_true (GTK_IS_BUTTON (mode_button));
  g_assert_false (gtk_widget_get_visible (mode_button));

  g_object_set (bar, "mode-symbol", "", NULL);
  g_assert_false (gtk_widget_get_visible (mode_button));

  g_object_set (bar, "mode-symbol", "あ", NULL);
  g_assert_true (gtk_widget_get_visible (mode_button));

  g_object_set (bar, "mode-symbol", NULL, NULL);
  g_assert_false (gtk_widget_get_visible (mode_button));

  menu = g_menu_new ();
  g_object_set (bar, "mode-menu", menu, NULL);
  g_assert_true (gtk_widget_get_visible (mode_button));

  g_object_set (bar, "mode-menu", NULL, NULL);
  g_assert_false (gtk_widget_get_visible (mode_button));

  {
    PosCompleter *completer = pos_completer_manager_get_default_completer (completer_manager);

    if (completer) {
      pos_input_surface_set_completer (surface, completer);
      g_object_set (bar, "mode-symbol", "あ", NULL);
      g_assert_true (gtk_widget_get_visible (mode_button));
      pos_input_surface_set_completer (surface, NULL);
      g_assert_false (gtk_widget_get_visible (mode_button));
    }
  }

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
  g_test_add_func ("/pos/osk-input-surface/vk-paste", test_input_surface_vk_paste);
  g_test_add_func ("/pos/osk-input-surface/completion-bar-mode-button",
                   test_completion_bar_mode_button_visibility);

  ret = g_test_run ();

  pos_uninit ();
  return ret;
}
