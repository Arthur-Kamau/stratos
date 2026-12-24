package gui;

/// GUI module for Stratos — native widgets rendered with SDL2/Skia.
///
/// Usage (unqualified — recommended):
///   use gui;
///   val app = App("My App", 800, 600);
///   app.root(Center([Text("Hello, GUI!")]));
///   app.run();
///
/// Usage (qualified):
///   use gui;
///   val app = gui.App("My App", 800, 600);
///   app.root(gui.Center([gui.Text("Hello, GUI!")]));
///   app.run();

// ============================================================
// Native function declarations
// ============================================================

// App lifecycle
fn __gui_app_create(title: string, width: int, height: int) bool;
fn __gui_app_run() bool;
fn __gui_app_quit() bool;
fn __gui_app_set_root(widgetId: int) bool;
fn __gui_app_set_theme(theme: string) bool;
fn __gui_app_set_fps(fps: int) bool;

// Widget creation
fn __gui_text_create(text: string) int;
fn __gui_text_set_content(id: int, text: string) bool;
fn __gui_text_set_font_size(id: int, size: float) bool;
fn __gui_text_set_color(id: int, r: int, g: int, b: int) bool;
fn __gui_text_set_bold(id: int) bool;
fn __gui_text_set_align(id: int, align: string) bool;
fn __gui_text_set_weight(id: int, weight: string) bool;
fn __gui_text_set_italic(id: int, italic: bool) bool;
fn __gui_text_set_font_family(id: int, family: string) bool;

// Generic typography (works on Text, Button, Icon, etc.)
fn __gui_widget_set_font_size(id: int, size: float) bool;
fn __gui_widget_set_text_color(id: int, r: int, g: int, b: int) bool;
fn __gui_widget_set_font_weight(id: int, weight: string) bool;
fn __gui_widget_set_font_family(id: int, family: string) bool;
fn __gui_widget_set_italic(id: int, italic: bool) bool;

fn __gui_button_create(label: string) int;
fn __gui_button_set_color(id: int, r: int, g: int, b: int) bool;

fn __gui_box_create() int;
fn __gui_image_create(path: string) int;

fn __gui_textfield_create(placeholder: string) int;
fn __gui_textfield_get_value(id: int) string;
fn __gui_textfield_set_value(id: int, value: string) bool;

fn __gui_textarea_create(placeholder: string) int;
fn __gui_textarea_get_value(id: int) string;
fn __gui_textarea_set_value(id: int, value: string) bool;

fn __gui_checkbox_create(label: string) int;
fn __gui_checkbox_is_checked(id: int) bool;

fn __gui_radiobutton_create(label: string, group: string) int;
fn __gui_radiobutton_is_selected(id: int) bool;

fn __gui_dropdown_create(placeholder: string) int;
fn __gui_dropdown_add_item(id: int, item: string) bool;
fn __gui_dropdown_get_selected(id: int) string;
fn __gui_dropdown_get_selected_index(id: int) int;
fn __gui_dropdown_set_selected(id: int, index: int) bool;

fn __gui_icon_create(icon: string, size: float) int;
fn __gui_icon_set_color(id: int, r: int, g: int, b: int) bool;

fn __gui_slider_create(min: float, max: float) int;
fn __gui_slider_get_value(id: int) float;

fn __gui_switch_create() int;
fn __gui_switch_is_on(id: int) bool;

fn __gui_appbar_create(title: string) int;

fn __gui_dialog_create(title: string) int;
fn __gui_dialog_open(id: int, open: bool) bool;

fn __gui_drawer_create(width: float) int;
fn __gui_drawer_open(id: int, open: bool) bool;
fn __gui_drawer_is_open(id: int) bool;

fn __gui_tabbar_create() int;
fn __gui_tabbar_add_tab(id: int, label: string) bool;
fn __gui_tabbar_get_active(id: int) int;
fn __gui_tabbar_set_active(id: int, index: int) bool;

fn __gui_menu_create() int;
fn __gui_menu_add_item(id: int, label: string) bool;
fn __gui_menu_add_separator(id: int) bool;
fn __gui_menu_show(id: int, x: float, y: float) bool;
fn __gui_menu_hide(id: int) bool;

fn __gui_padding_create(all: float) int;

// Layout creation
fn __gui_row_create(spacing: float) int;
fn __gui_row_set_alignment(id: int, main: string, cross: string) bool;
fn __gui_column_create(spacing: float) int;
fn __gui_column_set_alignment(id: int, main: string, cross: string) bool;
fn __gui_stack_create() int;
fn __gui_center_create() int;
fn __gui_spacer_create(size: float) int;
fn __gui_scrollview_create() int;
fn __gui_grid_create(columns: int, spacing: float) int;

// Widget operations
fn __gui_widget_add_child(parentId: int, childId: int) bool;
fn __gui_widget_set_size(id: int, width: float, height: float) bool;
fn __gui_widget_set_padding(id: int, all: float) bool;
fn __gui_widget_set_margin(id: int, all: float) bool;
fn __gui_widget_set_background(id: int, r: int, g: int, b: int) bool;
fn __gui_widget_set_border(id: int, width: float, r: int, g: int, b: int) bool;
fn __gui_widget_set_border_radius(id: int, radius: float) bool;
fn __gui_widget_set_shadow(id: int) bool;
fn __gui_widget_set_visible(id: int, visible: bool) bool;
fn __gui_widget_set_enabled(id: int, enabled: bool) bool;
fn __gui_widget_set_flex(id: int, flex: float) bool;
fn __gui_widget_set_opacity(id: int, opacity: float) bool;

// Event handlers (closure-based)
fn __gui_widget_set_onclick(id: int, callback: any) int;
fn __gui_widget_set_onchange(id: int, callback: any) int;
fn __gui_widget_set_onsubmit(id: int, callback: any) int;
fn __gui_widget_set_onmouseenter(id: int, callback: any) int;
fn __gui_widget_set_onmouseleave(id: int, callback: any) int;
fn __gui_widget_set_onkeypress(id: int, callback: any) int;

// State management (legacy)
fn __gui_state_create(initial: any) int;
fn __gui_state_get(id: int) any;
fn __gui_state_set(id: int, value: any) bool;
fn __gui_state_watch(stateId: int, callbackId: int) bool;

// Signal system (advanced reactivity)
fn __gui_signal_create(initial: any) int;
fn __gui_signal_get(id: int) any;
fn __gui_signal_set(id: int, value: any) bool;
fn __gui_signal_peek(id: int) any;
fn __gui_signal_bind_text(signalId: int, widgetId: int, closure: any) bool;
fn __gui_set_click_closure(widgetId: int, closure: any) bool;
fn __gui_set_change_closure(widgetId: int, closure: any) bool;

// Animations: a value that moves from one number to another over a duration (seconds)
fn __gui_anim_create(from: float, to: float, duration: float, easing: string) int;
fn __gui_anim_start(id: int) bool;
fn __gui_anim_stop(id: int) bool;
fn __gui_anim_reset(id: int) bool;
fn __gui_anim_get_value(id: int) float;
fn __gui_anim_is_running(id: int) bool;
fn __gui_anim_destroy(id: int) bool;
fn __gui_effect_create(closure: any) int;
fn __gui_effect_dispose(id: int) bool;
fn __gui_computed_create(closure: any) int;
fn __gui_computed_get(id: int) any;
fn __gui_batch(closure: any) bool;
fn __gui_untrack(closure: any) any;
fn __gui_on_cleanup(closure: any) bool;

// Router
fn __gui_router_create() int;
fn __gui_router_add_route(routerId: int, path: string, builder: any) bool;
fn __gui_router_add_guard(routerId: int, path: string, guardFn: any) bool;
fn __gui_router_set_not_found(routerId: int, builder: any) bool;
fn __gui_router_navigate(routerId: int, path: string) bool;
fn __gui_router_back(routerId: int) bool;
fn __gui_router_forward(routerId: int) bool;
fn __gui_router_replace(routerId: int, path: string) bool;
fn __gui_router_get_param(routerId: int, name: string) string;
fn __gui_router_get_query(routerId: int, name: string) string;
fn __gui_router_get_path(routerId: int) string;
fn __gui_router_get_widget(routerId: int) int;

// Store
fn __gui_store_create() int;
fn __gui_store_get(id: int, key: string) any;
fn __gui_store_set(id: int, key: string, value: any) bool;
fn __gui_store_subscribe(id: int, key: string, callback: any) int;
fn __gui_store_unsubscribe(subscriptionId: int) bool;

// Context
fn __gui_context_create(name: string, defaultValue: any) int;
fn __gui_context_provide(contextId: int, value: any) bool;
fn __gui_context_consume(contextId: int) any;

// Lifecycle hooks
fn __gui_lifecycle_on_mount(widgetId: int, callback: any) bool;
fn __gui_lifecycle_on_destroy(widgetId: int, callback: any) bool;
fn __gui_lifecycle_on_update(widgetId: int, callback: any) bool;
fn __gui_lifecycle_trigger_mount(widgetId: int) bool;
fn __gui_lifecycle_trigger_destroy(widgetId: int) bool;

// Phase 8 widgets
fn __gui_card_create(elevation: float) int;
fn __gui_divider_create(vertical: bool, thickness: float) int;
fn __gui_badge_create(label: string) int;
fn __gui_badge_set_label(id: int, label: string) bool;
fn __gui_tooltip_create(message: string) int;
fn __gui_chip_create(label: string) int;
fn __gui_chip_set_selected(id: int, selected: bool) bool;
fn __gui_chip_is_selected(id: int) bool;
fn __gui_fab_create(icon: string) int;
fn __gui_progressbar_create(value: float) int;
fn __gui_progressbar_set_value(id: int, value: float) bool;
fn __gui_progressbar_set_indeterminate(id: int, indeterminate: bool) bool;
fn __gui_circular_progress_create(value: float) int;
fn __gui_circular_progress_set_value(id: int, value: float) bool;
fn __gui_snackbar_create(message: string) int;
fn __gui_snackbar_show(id: int) bool;
fn __gui_snackbar_hide(id: int) bool;
fn __gui_snackbar_set_message(id: int, message: string) bool;
fn __gui_wrap_create(spacing: float, runSpacing: float) int;
fn __gui_expansion_panel_create(title: string) int;
fn __gui_expansion_panel_set_expanded(id: int, expanded: bool) bool;
fn __gui_expansion_panel_is_expanded(id: int) bool;
fn __gui_scaffold_create() int;
fn __gui_scaffold_set_appbar(scaffoldId: int, appbarId: int) bool;
fn __gui_scaffold_set_body(scaffoldId: int, bodyId: int) bool;
fn __gui_scaffold_set_fab(scaffoldId: int, fabId: int) bool;
fn __gui_bottomnav_create() int;
fn __gui_bottomnav_add_item(id: int, icon: string, label: string) bool;
fn __gui_bottomnav_get_active(id: int) int;
fn __gui_bottomnav_set_active(id: int, index: int) bool;

// Form system
fn __gui_form_create() int;
fn __gui_form_add_field(formId: int, name: string, fieldId: int) bool;
fn __gui_form_validate(formId: int) bool;
fn __gui_form_reset(formId: int) bool;
fn __gui_form_submit(formId: int) bool;
fn __gui_form_set_onsubmit(formId: int, callback: any) bool;
fn __gui_formfield_create(label: string, inputId: int) int;
fn __gui_formfield_add_required(fieldId: int, errorMsg: string) bool;
fn __gui_formfield_add_min_length(fieldId: int, minLen: int, errorMsg: string) bool;
fn __gui_formfield_add_max_length(fieldId: int, maxLen: int, errorMsg: string) bool;
fn __gui_formfield_add_email(fieldId: int, errorMsg: string) bool;
fn __gui_formfield_get_error(fieldId: int) string;

// Gesture detection (Phase 8.2)
fn __gui_gesture_detector_create() int;
fn __gui_gesture_set_on_double_tap(id: int, callback: any) bool;
fn __gui_gesture_set_on_long_press(id: int, callback: any) bool;
fn __gui_gesture_set_on_drag_start(id: int, callback: any) bool;
fn __gui_gesture_set_on_drag(id: int, callback: any) bool;
fn __gui_gesture_set_on_drag_end(id: int, callback: any) bool;
fn __gui_gesture_set_on_swipe(id: int, callback: any) bool;

// Error boundary (Phase 8.4)
fn __gui_error_boundary_create() int;
fn __gui_error_boundary_set_fallback(id: int, fallbackId: int) bool;
fn __gui_error_boundary_set_on_error(id: int, callback: any) bool;
fn __gui_error_boundary_set_error(id: int, message: string) bool;
fn __gui_error_boundary_reset(id: int) bool;
fn __gui_error_boundary_has_error(id: int) bool;

// MediaQuery / Responsive (Phase 8.5)
fn __gui_media_query_width() float;
fn __gui_media_query_height() float;
fn __gui_media_query_orientation() string;
fn __gui_media_query_breakpoint() string;
fn __gui_responsive_create() int;
fn __gui_responsive_set_mobile(id: int, builder: any) bool;
fn __gui_responsive_set_tablet(id: int, builder: any) bool;
fn __gui_responsive_set_desktop(id: int, builder: any) bool;

// Async widgets (Phase 9.2)
fn __gui_future_builder_create() int;
fn __gui_future_builder_set_loading(id: int, loadingId: int) bool;
fn __gui_future_builder_set_success(id: int, successId: int) bool;
fn __gui_future_builder_set_error(id: int, errorId: int) bool;
fn __gui_future_builder_set_state(id: int, state: string) bool;
fn __gui_future_builder_get_state(id: int) string;
fn __gui_suspense_create() int;
fn __gui_suspense_set_fallback(id: int, fallbackId: int) bool;
fn __gui_suspense_set_ready(id: int, ready: bool) bool;

// Transition animations (Phase 9.3)
fn __gui_animated_container_create(duration: float) int;
fn __gui_animated_container_set_target_width(id: int, width: float) bool;
fn __gui_animated_container_set_target_height(id: int, height: float) bool;
fn __gui_fade_transition_create(duration: float) int;
fn __gui_fade_transition_fade_in(id: int) bool;
fn __gui_fade_transition_fade_out(id: int) bool;
fn __gui_slide_transition_create(direction: string, duration: float) int;
fn __gui_slide_transition_slide_in(id: int) bool;
fn __gui_slide_transition_slide_out(id: int) bool;
fn __gui_scale_transition_create(duration: float) int;
fn __gui_scale_transition_scale_in(id: int) bool;
fn __gui_scale_transition_scale_out(id: int) bool;

fn __gui_destroy_widget(id: int) bool;
fn __gui_destroy_all() bool;

// Font management
fn __gui_font_register_file(family: string, path: string, variant: string) bool;
fn __gui_font_register_url(family: string, url: string, variant: string) bool;
fn __gui_font_set_default(family: string) bool;

// ============================================================
// App class
// ============================================================

/// Application window and event loop.
///
/// Example:
///   val app = gui.App("My App", 800, 600);
///   app.root(gui.Text("Hello!"));
///   app.run();
class App {
    var title: string;
    var width: int;
    var height: int;
    var rootWidget: int;

    constructor(title: string, width: int, height: int) {
        this.title = title;
        this.width = width;
        this.height = height;
        this.rootWidget = 0;
        __gui_app_create(title, width, height);
    }

    /// Set the root widget of the application.
    pub fn root(widget: int) void {
        this.rootWidget = widget;
        __gui_app_set_root(widget);
    }

    /// Start the event loop (blocks until window is closed).
    pub fn run() void {
        __gui_app_run();
    }

    /// Stop the event loop.
    pub fn quit() void {
        __gui_app_quit();
    }

    /// Set the color theme ("light" or "dark").
    pub fn setTheme(theme: string) void {
        __gui_app_set_theme(theme);
    }

    /// Set target frames per second.
    pub fn setFPS(fps: int) void {
        __gui_app_set_fps(fps);
    }
}

// ============================================================
// State management
// ============================================================

/// Reactive state container.
///
/// Example:
///   val count = State(0);
///   println(count.get());
///   count.set(count.get() + 1);
class State {
    var id: int;

    constructor(initial: any) {
        this.id = __gui_signal_create(initial);
    }

    pub fn get() any {
        return __gui_signal_get(this.id);
    }

    pub fn set(value: any) void {
        __gui_signal_set(this.id, value);
    }
}

/// Derived state that computes a value from other state.
/// Wraps Computed (Signal-based) for automatic dependency tracking.
class DerivedState {
    var id: int;

    constructor(compute: any) {
        this.id = __gui_computed_create(compute);
    }

    pub fn get() any {
        return __gui_computed_get(this.id);
    }
}

// ============================================================
// Signal — fine-grained reactive primitive
// ============================================================

/// Reactive signal with auto-tracking.
/// When read inside a createEffect() callback, the effect automatically
/// re-runs when this signal changes.
///
/// Example:
///   val count = Signal(0);
///   createEffect(fn() void {
///       println("Count changed: ${count.get()}");
///   });
///   count.set(1);  // effect re-runs automatically
class Signal {
    var id: int;

    constructor(initial: any) {
        this.id = __gui_signal_create(initial);
    }

    /// Get the value. If called inside an effect, subscribes the effect.
    pub fn get() any {
        return __gui_signal_get(this.id);
    }

    /// Set the value. Notifies all subscribed effects.
    pub fn set(value: any) void {
        __gui_signal_set(this.id, value);
    }

    /// Read without tracking (won't subscribe the current effect).
    pub fn peek() any {
        return __gui_signal_peek(this.id);
    }
}

/// Computed (memoized) signal that derives from other signals.
/// Automatically recomputes when any dependency changes.
///
/// Example:
///   val count = Signal(5);
///   val doubled = Computed(fn() any => count.get() as int * 2);
///   println(doubled.get());  // 10
///   count.set(10);
///   println(doubled.get());  // 20
class Computed {
    var id: int;

    constructor(compute: any) {
        this.id = __gui_computed_create(compute);
    }

    /// Get the cached value. Recomputes if dependencies changed.
    pub fn get() any {
        return __gui_computed_get(this.id);
    }
}

/// Create a reactive side-effect that auto-tracks signal dependencies.
/// Returns an effect ID that can be passed to disposeEffect().
///
/// Example:
///   val name = Signal("World");
///   val effectId = createEffect(fn() void {
///       println("Hello, ${name.get()}!");
///   });
///   name.set("Stratos");  // prints "Hello, Stratos!"
fn createEffect(closure: any) int {
    return __gui_effect_create(closure);
}

/// Dispose (stop) a previously created effect.
fn disposeEffect(id: int) void {
    __gui_effect_dispose(id);
}

/// Batch multiple signal updates — effects only run once at the end.
///
/// Example:
///   batch(fn() void {
///       x.set(1);
///       y.set(2);
///       z.set(3);
///       // effects that depend on x, y, z only run once here
///   });
fn batch(closure: any) void {
    __gui_batch(closure);
}

/// Read signals without tracking — the current effect won't subscribe.
///
/// Example:
///   createEffect(fn() void {
///       val tracked = count.get();     // subscribes
///       val ignored = untrack(fn() any => other.get());  // doesn't subscribe
///   });
fn untrack(closure: any) any {
    return __gui_untrack(closure);
}

/// Register a cleanup function for the current effect.
/// Runs before the effect re-executes or when disposed.
///
/// Example:
///   createEffect(fn() void {
///       val timer = startTimer();
///       onCleanup(fn() void { stopTimer(timer); });
///   });
fn onCleanup(closure: any) void {
    __gui_on_cleanup(closure);
}

// ============================================================
// Widget helper — adds children to a parent
// ============================================================

fn addChildren(parentId: int, children: array<int>) int {
    for val child in children {
        __gui_widget_add_child(parentId, child);
    }
    return parentId;
}

// ============================================================
// Text widget
// ============================================================

/// Create a text label.
fn Text(text: string) int {
    return __gui_text_create(text);
}

/// Create a styled text label.
fn StyledText(text: string, fontSize: float, r: int, g: int, b: int) int {
    val id = __gui_text_create(text);
    __gui_text_set_font_size(id, fontSize);
    __gui_text_set_color(id, r, g, b);
    return id;
}

/// Create bold text.
fn BoldText(text: string, fontSize: float) int {
    val id = __gui_text_create(text);
    __gui_text_set_font_size(id, fontSize);
    __gui_text_set_bold(id);
    return id;
}

// ============================================================
// Button widget
// ============================================================

/// Create a clickable button.
fn Button(label: string) int {
    return __gui_button_create(label);
}

/// Create a colored button.
fn ColoredButton(label: string, r: int, g: int, b: int) int {
    val id = __gui_button_create(label);
    __gui_button_set_color(id, r, g, b);
    return id;
}

// ============================================================
// Container / Box
// ============================================================

/// Create a generic container box.
fn Box(children: array<int>) int {
    val id = __gui_box_create();
    return addChildren(id, children);
}

/// Create a styled container.
fn Container(r: int, g: int, b: int, borderRadius: float, children: array<int>) int {
    val id = __gui_box_create();
    __gui_widget_set_background(id, r, g, b);
    __gui_widget_set_border_radius(id, borderRadius);
    return addChildren(id, children);
}

// ============================================================
// Image widget
// ============================================================

/// Display an image from a file path.
fn Image(path: string) int {
    return __gui_image_create(path);
}

/// Display an image with a fixed size.
fn SizedImage(path: string, width: float, height: float) int {
    val id = __gui_image_create(path);
    __gui_widget_set_size(id, width, height);
    return id;
}

// ============================================================
// Input widgets
// ============================================================

/// Create a single-line text input field.
fn TextField(placeholder: string) int {
    return __gui_textfield_create(placeholder);
}

/// Get the current value of a text field.
fn getTextFieldValue(id: int) string {
    return __gui_textfield_get_value(id);
}

/// Set the value of a text field.
fn setTextFieldValue(id: int, value: string) void {
    __gui_textfield_set_value(id, value);
}

/// Create a multi-line text input area.
fn TextArea(placeholder: string) int {
    return __gui_textarea_create(placeholder);
}

/// Get the current value of a text area.
fn getTextAreaValue(id: int) string {
    return __gui_textarea_get_value(id);
}

/// Set the value of a text area.
fn setTextAreaValue(id: int, value: string) void {
    __gui_textarea_set_value(id, value);
}

/// Create a checkbox with a label.
fn Checkbox(label: string) int {
    return __gui_checkbox_create(label);
}

/// Check if a checkbox is checked.
fn isChecked(id: int) bool {
    return __gui_checkbox_is_checked(id);
}

/// Create a radio button with a label and group name.
/// Only one radio button per group can be selected at a time.
fn RadioButton(label: string, group: string) int {
    return __gui_radiobutton_create(label, group);
}

/// Check if a radio button is selected.
fn isRadioSelected(id: int) bool {
    return __gui_radiobutton_is_selected(id);
}

/// Create a dropdown/select widget.
fn Dropdown(placeholder: string) int {
    return __gui_dropdown_create(placeholder);
}

/// Add an item to a dropdown.
fn addDropdownItem(id: int, item: string) void {
    __gui_dropdown_add_item(id, item);
}

/// Get the selected item text from a dropdown.
fn getDropdownSelected(id: int) string {
    return __gui_dropdown_get_selected(id);
}

/// Get the selected index from a dropdown (-1 if none).
fn getDropdownSelectedIndex(id: int) int {
    return __gui_dropdown_get_selected_index(id);
}

/// Set the selected index of a dropdown.
fn setDropdownSelected(id: int, index: int) void {
    __gui_dropdown_set_selected(id, index);
}

/// Create an icon widget (Unicode character or symbol).
fn Icon(icon: string, size: float) int {
    return __gui_icon_create(icon, size);
}

/// Create a range slider.
fn Slider(min: float, max: float) int {
    return __gui_slider_create(min, max);
}

/// Get the current slider value.
fn getSliderValue(id: int) float {
    return __gui_slider_get_value(id);
}

/// Create a toggle switch.
fn Switch() int {
    return __gui_switch_create();
}

/// Check if a switch is on.
fn isSwitchOn(id: int) bool {
    return __gui_switch_is_on(id);
}

// ============================================================
// Layout widgets
// ============================================================

/// Arrange children in a horizontal row.
fn Row(spacing: float, children: array<int>) int {
    val id = __gui_row_create(spacing);
    return addChildren(id, children);
}

/// Create a row with alignment options.
fn AlignedRow(spacing: float, mainAlign: string, crossAlign: string, children: array<int>) int {
    val id = __gui_row_create(spacing);
    __gui_row_set_alignment(id, mainAlign, crossAlign);
    return addChildren(id, children);
}

/// Arrange children in a vertical column.
fn Column(spacing: float, children: array<int>) int {
    val id = __gui_column_create(spacing);
    return addChildren(id, children);
}

/// Create a column with alignment options.
fn AlignedColumn(spacing: float, mainAlign: string, crossAlign: string, children: array<int>) int {
    val id = __gui_column_create(spacing);
    __gui_column_set_alignment(id, mainAlign, crossAlign);
    return addChildren(id, children);
}

/// Stack children on top of each other (z-axis).
fn Stack(children: array<int>) int {
    val id = __gui_stack_create();
    return addChildren(id, children);
}

/// Center a child widget.
fn Center(children: array<int>) int {
    val id = __gui_center_create();
    return addChildren(id, children);
}

/// Wrap children with padding on all sides.
fn Padding(all: float, children: array<int>) int {
    val id = __gui_padding_create(all);
    return addChildren(id, children);
}

/// Create flexible space between widgets.
fn Spacer() int {
    return __gui_spacer_create(0.0);
}

/// Create a fixed-size spacer.
fn FixedSpacer(size: float) int {
    return __gui_spacer_create(size);
}

/// Create a scrollable container.
fn ScrollView(children: array<int>) int {
    val id = __gui_scrollview_create();
    return addChildren(id, children);
}

/// Create a grid layout.
fn Grid(columns: int, spacing: float, children: array<int>) int {
    val id = __gui_grid_create(columns, spacing);
    return addChildren(id, children);
}

// ============================================================
// Navigation widgets
// ============================================================

/// Create a top app bar with a title.
fn AppBar(title: string) int {
    return __gui_appbar_create(title);
}

/// Create a modal dialog.
fn Dialog(title: string, children: array<int>) int {
    val id = __gui_dialog_create(title);
    return addChildren(id, children);
}

/// Open or close a dialog.
fn openDialog(id: int, open: bool) void {
    __gui_dialog_open(id, open);
}

/// Create a side drawer panel.
fn Drawer(width: float, children: array<int>) int {
    val id = __gui_drawer_create(width);
    return addChildren(id, children);
}

/// Open or close a drawer.
fn openDrawer(id: int, open: bool) void {
    __gui_drawer_open(id, open);
}

/// Check if a drawer is open.
fn isDrawerOpen(id: int) bool {
    return __gui_drawer_is_open(id);
}

/// Create a tab bar with labeled tabs.
fn TabBar(tabs: array<string>) int {
    val id = __gui_tabbar_create();
    for val tab in tabs {
        __gui_tabbar_add_tab(id, tab);
    }
    return id;
}

/// Get the active tab index.
fn getActiveTab(id: int) int {
    return __gui_tabbar_get_active(id);
}

/// Set the active tab index.
fn setActiveTab(id: int, index: int) void {
    __gui_tabbar_set_active(id, index);
}

/// Create a context menu.
fn Menu() int {
    return __gui_menu_create();
}

/// Add a menu item.
fn addMenuItem(id: int, label: string) void {
    __gui_menu_add_item(id, label);
}

/// Add a separator line to a menu.
fn addMenuSeparator(id: int) void {
    __gui_menu_add_separator(id);
}

/// Show a menu at a position.
fn showMenu(id: int, x: float, y: float) void {
    __gui_menu_show(id, x, y);
}

/// Hide a menu.
fn hideMenu(id: int) void {
    __gui_menu_hide(id);
}

// ============================================================
// Event handler helpers
// ============================================================

/// Update the text content of a Text widget.
fn setText(id: int, text: string) void {
    __gui_text_set_content(id, text);
}

/// Set a click handler on a widget. Callback is a closure: fn() void { ... }
fn onClick(id: int, callback: any) void {
    __gui_widget_set_onclick(id, callback);
}

/// Set a change handler on a text input or dropdown.
fn onChange(id: int, callback: any) void {
    __gui_widget_set_onchange(id, callback);
}

/// What STUI's `onClick={...}` becomes: the handler runs when the widget is clicked.
fn bindClick(id: int, handler: any) void {
    onClick(id, handler);
}

/// What STUI's `onChange={...}` becomes: the handler runs when the widget's value changes.
fn bindChange(id: int, handler: any) void {
    onChange(id, handler);
}

/// Keeps a text widget showing what `format()` returns: the text is set now, and again
/// whenever a State or Signal that `format` reads changes. Returns the effect's ID
/// (for disposeEffect). STUI uses it for a Text that shows state: "Count: ${count}".
fn bindText(id: int, format: any) int {
    return createEffect(fn() void {
        setText(id, format());
    });
}

/// Set a submit handler on a text field.
fn onSubmit(id: int, callback: any) void {
    __gui_widget_set_onsubmit(id, callback);
}

/// Set a mouse enter handler.
fn onMouseEnter(id: int, callback: any) void {
    __gui_widget_set_onmouseenter(id, callback);
}

/// Set a mouse leave handler.
fn onMouseLeave(id: int, callback: any) void {
    __gui_widget_set_onmouseleave(id, callback);
}

/// Set a key press handler.
fn onKeyPress(id: int, callback: any) void {
    __gui_widget_set_onkeypress(id, callback);
}

// ============================================================
// Typography helpers
// ============================================================

/// Set font size on any widget (Text, Button, etc.).
fn setFontSize(id: int, size: float) void {
    __gui_widget_set_font_size(id, size);
}

/// Set text color on any widget (Text, Button, Icon).
fn setTextColor(id: int, r: int, g: int, b: int) void {
    __gui_widget_set_text_color(id, r, g, b);
}

/// Set font weight: "thin","light","regular","medium","semibold","bold","extrabold","black".
fn setFontWeight(id: int, weight: string) void {
    __gui_widget_set_font_weight(id, weight);
}

/// Set font family (e.g. "sans-serif", "monospace", "serif").
fn setFontFamily(id: int, family: string) void {
    __gui_widget_set_font_family(id, family);
}

/// Set italic style.
fn setItalic(id: int, italic: bool) void {
    __gui_widget_set_italic(id, italic);
}

/// Set text alignment on a Text widget: "left", "center", "right".
fn setTextAlign(id: int, align: string) void {
    __gui_text_set_align(id, align);
}

/// Create text with full typography control.
fn StyledTextFull(text: string, fontSize: float, r: int, g: int, b: int, weight: string, family: string) int {
    val id = __gui_text_create(text);
    __gui_text_set_font_size(id, fontSize);
    __gui_text_set_color(id, r, g, b);
    __gui_text_set_weight(id, weight);
    __gui_text_set_font_family(id, family);
    return id;
}

/// Create italic text.
fn ItalicText(text: string, fontSize: float) int {
    val id = __gui_text_create(text);
    __gui_text_set_font_size(id, fontSize);
    __gui_text_set_italic(id, true);
    return id;
}

/// Create monospace text (code-style).
fn MonoText(text: string, fontSize: float) int {
    val id = __gui_text_create(text);
    __gui_text_set_font_size(id, fontSize);
    __gui_text_set_font_family(id, "monospace");
    return id;
}

// ============================================================
// Font management
// ============================================================

/// Register a font from a local .ttf or .otf file.
/// Variant: "regular", "bold", "italic", "bolditalic", "variable"
///
/// Example:
///   registerFontFile("MyFont", "/path/to/MyFont-Regular.ttf");
///   registerFontFile("MyFont", "/path/to/MyFont-Bold.ttf", "bold");
fn registerFontFile(family: string, path: string) void {
    __gui_font_register_file(family, path, "regular");
}

/// Register a font variant from a local file.
fn registerFontVariant(family: string, path: string, variant: string) void {
    __gui_font_register_file(family, path, variant);
}

/// Register a font from a URL (downloads and caches automatically).
/// Supports Google Fonts direct download links.
///
/// Example:
///   registerFontFromURL("Roboto", "https://github.com/google/fonts/raw/main/ofl/roboto/Roboto%5Bwdth%2Cwght%5D.ttf");
fn registerFontFromURL(family: string, url: string) void {
    __gui_font_register_url(family, url, "regular");
}

/// Register a font variant from a URL.
fn registerFontVariantFromURL(family: string, url: string, variant: string) void {
    __gui_font_register_url(family, url, variant);
}

/// Set the default font family for all text rendering.
/// Inter is the default. Call this to change it.
///
/// Example:
///   setDefaultFont("Roboto");
fn setDefaultFont(family: string) void {
    __gui_font_set_default(family);
}

// ============================================================
// Style helpers
// ============================================================

/// Set the size of a widget.
fn setSize(id: int, width: float, height: float) void {
    __gui_widget_set_size(id, width, height);
}

/// Set padding on all sides.
fn setPadding(id: int, all: float) void {
    __gui_widget_set_padding(id, all);
}

/// Set margin on all sides.
fn setMargin(id: int, all: float) void {
    __gui_widget_set_margin(id, all);
}

/// Set background color (RGB).
fn setBackground(id: int, r: int, g: int, b: int) void {
    __gui_widget_set_background(id, r, g, b);
}

/// Set border.
fn setBorder(id: int, width: float, r: int, g: int, b: int) void {
    __gui_widget_set_border(id, width, r, g, b);
}

/// Set border radius (rounded corners).
fn setBorderRadius(id: int, radius: float) void {
    __gui_widget_set_border_radius(id, radius);
}

/// Add a drop shadow.
fn setShadow(id: int) void {
    __gui_widget_set_shadow(id);
}

/// Set visibility.
fn setVisible(id: int, visible: bool) void {
    __gui_widget_set_visible(id, visible);
}

/// Set enabled/disabled state.
fn setEnabled(id: int, enabled: bool) void {
    __gui_widget_set_enabled(id, enabled);
}

/// Set flex grow factor.
fn setFlex(id: int, flex: float) void {
    __gui_widget_set_flex(id, flex);
}

/// Set opacity (0.0 to 1.0).
fn setOpacity(id: int, opacity: float) void {
    __gui_widget_set_opacity(id, opacity);
}

// ============================================================
// Router — Client-side navigation
// ============================================================

/// Router for single-page app navigation.
///   val router = Router();
///   router.route("/", fn() int => HomePage());
///   router.route("/user/:id", fn() int => UserPage(router.param("id")));
///   router.notFound(fn() int => NotFoundPage());
///   router.navigate("/");
class Router {
    var id: int;

    constructor() {
        this.id = __gui_router_create();
    }

    /// Register a route with a path pattern and builder function.
    /// Patterns: "/" (exact), "/user/:id" (param), "/files/*" (wildcard)
    pub fn route(path: string, builder: any) void {
        __gui_router_add_route(this.id, path, builder);
    }

    /// Add a guard function to a route. Guard returns bool.
    pub fn guard(path: string, guardFn: any) void {
        __gui_router_add_guard(this.id, path, guardFn);
    }

    /// Set the 404 handler.
    pub fn notFound(builder: any) void {
        __gui_router_set_not_found(this.id, builder);
    }

    /// Navigate to a path. Matches route and executes builder.
    pub fn navigate(path: string) void {
        __gui_router_navigate(this.id, path);
    }

    /// Go back in history.
    pub fn back() void {
        __gui_router_back(this.id);
    }

    /// Go forward in history.
    pub fn forward() void {
        __gui_router_forward(this.id);
    }

    /// Replace current route without adding to history.
    pub fn replace(path: string) void {
        __gui_router_replace(this.id, path);
    }

    /// Get a route parameter value (e.g., ":id" → param("id")).
    pub fn param(name: string) string {
        return __gui_router_get_param(this.id, name);
    }

    /// Get a query parameter value (e.g., "?q=hello" → query("q")).
    pub fn query(name: string) string {
        return __gui_router_get_query(this.id, name);
    }

    /// Get the current route path.
    pub fn currentPath() string {
        return __gui_router_get_path(this.id);
    }

    /// Get the widget ID of the current route.
    pub fn widget() int {
        return __gui_router_get_widget(this.id);
    }
}

/// Convenience: create a navigation link button.
fn Link(text: string, path: string, router: any) int {
    val btn = Button(text);
    onClick(btn, fn() void {
        router.navigate(path);
    });
    return btn;
}

// ============================================================
// Store — reactive key-value container
// ============================================================

class Store {
    var id: int;

    constructor() {
        this.id = __gui_store_create();
    }

    /// Read a field from the store.
    pub fn get(key: string) any {
        return __gui_store_get(this.id, key);
    }

    /// Write a field to the store, notifying subscribers.
    pub fn set(key: string, value: any) void {
        __gui_store_set(this.id, key, value);
    }

    /// Subscribe to changes on a specific key. Returns subscription ID.
    pub fn subscribe(key: string, callback: any) int {
        return __gui_store_subscribe(this.id, key, callback);
    }

    /// Remove a subscription by ID.
    pub fn unsubscribe(subscriptionId: int) void {
        __gui_store_unsubscribe(subscriptionId);
    }
}

// ============================================================
// Context — dependency injection
// ============================================================

class Context {
    pub var id: int;

    constructor(name: string, defaultValue: any) {
        this.id = __gui_context_create(name, defaultValue);
    }

    /// Provide a value into this context.
    pub fn provide(value: any) void {
        __gui_context_provide(this.id, value);
    }

    /// Consume the current value from this context.
    pub fn consume() any {
        return __gui_context_consume(this.id);
    }
}

// ============================================================
// Lifecycle hooks
// ============================================================

/// Register a callback that runs once after a widget is added to the tree.
fn onMount(widgetId: int, callback: any) void {
    __gui_lifecycle_on_mount(widgetId, callback);
}

/// Register a callback that runs when a widget is removed from the tree.
fn onDestroy(widgetId: int, callback: any) void {
    __gui_lifecycle_on_destroy(widgetId, callback);
}

/// Register a callback that runs when a widget is re-rendered.
fn onUpdate(widgetId: int, callback: any) void {
    __gui_lifecycle_on_update(widgetId, callback);
}

/// Trigger mount callbacks for a widget (call after adding to tree).
fn triggerMount(widgetId: int) void {
    __gui_lifecycle_trigger_mount(widgetId);
}

/// Trigger destroy callbacks for a widget (call before removing from tree).
fn triggerDestroy(widgetId: int) void {
    __gui_lifecycle_trigger_destroy(widgetId);
}

// ============================================================
// Phase 8 — New Widgets
// ============================================================

/// Create a card — elevated container with rounded corners and shadow.
fn Card(children: array<int>) int {
    val id = __gui_card_create(2.0);
    return addChildren(id, children);
}

/// Create a card with custom elevation.
fn ElevatedCard(elevation: float, children: array<int>) int {
    val id = __gui_card_create(elevation);
    return addChildren(id, children);
}

/// Create a horizontal divider line.
fn Divider() int {
    return __gui_divider_create(false, 1.0);
}

/// Create a vertical divider line.
fn VerticalDivider() int {
    return __gui_divider_create(true, 1.0);
}

/// Create a divider with custom thickness.
fn ThickDivider(thickness: float) int {
    return __gui_divider_create(false, thickness);
}

/// Create a badge with a text label (e.g., notification count).
fn Badge(label: string) int {
    return __gui_badge_create(label);
}

/// Update the badge label.
fn setBadgeLabel(id: int, label: string) void {
    __gui_badge_set_label(id, label);
}

/// Create a tooltip that shows a message on hover.
fn Tooltip(message: string, child: int) int {
    val id = __gui_tooltip_create(message);
    __gui_widget_add_child(id, child);
    return id;
}

/// Create a chip (small tag/filter element).
fn Chip(label: string) int {
    return __gui_chip_create(label);
}

/// Set chip selected state.
fn setChipSelected(id: int, selected: bool) void {
    __gui_chip_set_selected(id, selected);
}

/// Check if a chip is selected.
fn isChipSelected(id: int) bool {
    return __gui_chip_is_selected(id);
}

/// Create a floating action button.
fn FAB(icon: string) int {
    return __gui_fab_create(icon);
}

/// Create a linear progress bar (0.0 to 1.0).
fn ProgressBar(value: float) int {
    return __gui_progressbar_create(value);
}

/// Update the progress bar value.
fn setProgress(id: int, value: float) void {
    __gui_progressbar_set_value(id, value);
}

/// Set a progress bar to indeterminate mode (animated).
fn setProgressIndeterminate(id: int, indeterminate: bool) void {
    __gui_progressbar_set_indeterminate(id, indeterminate);
}

/// Create a circular progress indicator.
fn CircularProgress() int {
    return __gui_circular_progress_create(0.0);
}

/// Create a circular progress with a specific value (0.0 to 1.0).
fn CircularProgressValue(value: float) int {
    return __gui_circular_progress_create(value);
}

/// Update circular progress value.
fn setCircularProgress(id: int, value: float) void {
    __gui_circular_progress_set_value(id, value);
}

/// Create a snackbar (temporary message at bottom).
fn SnackBar(message: string) int {
    return __gui_snackbar_create(message);
}

/// Show a snackbar.
fn showSnackBar(id: int) void {
    __gui_snackbar_show(id);
}

/// Hide a snackbar.
fn hideSnackBar(id: int) void {
    __gui_snackbar_hide(id);
}

/// Update the snackbar message.
fn setSnackBarMessage(id: int, message: string) void {
    __gui_snackbar_set_message(id, message);
}

/// Create a wrap layout (flow, wraps to next line).
fn Wrap(spacing: float, children: array<int>) int {
    val id = __gui_wrap_create(spacing, spacing);
    return addChildren(id, children);
}

/// Create a wrap layout with custom run spacing.
fn WrapCustom(spacing: float, runSpacing: float, children: array<int>) int {
    val id = __gui_wrap_create(spacing, runSpacing);
    return addChildren(id, children);
}

/// Create an expansion panel (collapsible section).
fn ExpansionPanel(title: string, children: array<int>) int {
    val id = __gui_expansion_panel_create(title);
    return addChildren(id, children);
}

/// Set expansion panel expanded state.
fn setExpanded(id: int, expanded: bool) void {
    __gui_expansion_panel_set_expanded(id, expanded);
}

/// Check if an expansion panel is expanded.
fn isExpanded(id: int) bool {
    return __gui_expansion_panel_is_expanded(id);
}

/// Create a scaffold layout (appbar + body + optional FAB).
fn Scaffold(appBarId: int, bodyId: int) int {
    val id = __gui_scaffold_create();
    __gui_scaffold_set_appbar(id, appBarId);
    __gui_scaffold_set_body(id, bodyId);
    return id;
}

/// Create a scaffold with a floating action button.
fn ScaffoldWithFAB(appBarId: int, bodyId: int, fabId: int) int {
    val id = __gui_scaffold_create();
    __gui_scaffold_set_appbar(id, appBarId);
    __gui_scaffold_set_body(id, bodyId);
    __gui_scaffold_set_fab(id, fabId);
    return id;
}

/// Create a bottom navigation bar.
fn BottomNavBar() int {
    return __gui_bottomnav_create();
}

/// Add an item to a bottom nav bar.
fn addNavItem(id: int, icon: string, label: string) void {
    __gui_bottomnav_add_item(id, icon, label);
}

/// Get the active nav item index.
fn getActiveNavItem(id: int) int {
    return __gui_bottomnav_get_active(id);
}

/// Set the active nav item index.
fn setActiveNavItem(id: int, index: int) void {
    __gui_bottomnav_set_active(id, index);
}

// ============================================================
// Form system
// ============================================================

/// Create a form field with label wrapping an input widget.
fn FormField(label: string, inputId: int) int {
    return __gui_formfield_create(label, inputId);
}

/// Add a required validation rule to a form field.
fn addRequired(fieldId: int, errorMsg: string) void {
    __gui_formfield_add_required(fieldId, errorMsg);
}

/// Add a minimum length validation rule.
fn addMinLength(fieldId: int, minLen: int, errorMsg: string) void {
    __gui_formfield_add_min_length(fieldId, minLen, errorMsg);
}

/// Add a maximum length validation rule.
fn addMaxLength(fieldId: int, maxLen: int, errorMsg: string) void {
    __gui_formfield_add_max_length(fieldId, maxLen, errorMsg);
}

/// Add an email validation rule.
fn addEmailValidation(fieldId: int, errorMsg: string) void {
    __gui_formfield_add_email(fieldId, errorMsg);
}

/// Get the current error message of a form field.
fn getFieldError(fieldId: int) string {
    return __gui_formfield_get_error(fieldId);
}

/// Create a form from an array of field widget IDs.
fn Form(fields: array<int>) int {
    val id = __gui_form_create();
    for val field in fields {
        __gui_widget_add_child(id, field);
    }
    return id;
}

/// Create a form with named fields.
fn FormWithNames(names: array<string>, fieldIds: array<int>) int {
    val id = __gui_form_create();
    var i = 0;
    for val name in names {
        __gui_form_add_field(id, name, fieldIds[i]);
        i = i + 1;
    }
    return id;
}

/// Validate all fields in a form.
fn validateForm(formId: int) bool {
    return __gui_form_validate(formId);
}

/// Reset all field errors in a form.
fn resetForm(formId: int) void {
    __gui_form_reset(formId);
}

/// Submit a form (validates first, then calls onSubmit if valid).
fn submitForm(formId: int) void {
    __gui_form_submit(formId);
}

/// Set the submit callback for a form.
fn onFormSubmit(formId: int, callback: any) void {
    __gui_form_set_onsubmit(formId, callback);
}

// ============================================================
// Phase 8.2 — Gesture Detection
// ============================================================

/// Create a gesture detector that wraps a child widget.
/// Detects double-tap, long-press, drag, and swipe gestures.
fn GestureDetector(child: int) int {
    val id = __gui_gesture_detector_create();
    __gui_widget_add_child(id, child);
    return id;
}

/// Set a double-tap handler on a gesture detector.
fn onDoubleTap(id: int, callback: any) void {
    __gui_gesture_set_on_double_tap(id, callback);
}

/// Set a long-press handler on a gesture detector.
fn onLongPress(id: int, callback: any) void {
    __gui_gesture_set_on_long_press(id, callback);
}

/// Set a drag start handler. Callback: fn(x: float, y: float) void
fn onDragStart(id: int, callback: any) void {
    __gui_gesture_set_on_drag_start(id, callback);
}

/// Set a drag handler. Callback: fn(x: float, y: float, dx: float, dy: float) void
fn onDrag(id: int, callback: any) void {
    __gui_gesture_set_on_drag(id, callback);
}

/// Set a drag end handler. Callback: fn() void
fn onDragEnd(id: int, callback: any) void {
    __gui_gesture_set_on_drag_end(id, callback);
}

/// Set a swipe handler. Callback: fn(direction: string) void
/// Direction is one of: "left", "right", "up", "down"
fn onSwipe(id: int, callback: any) void {
    __gui_gesture_set_on_swipe(id, callback);
}

// ============================================================
// Phase 8.4 — Error Boundary
// ============================================================

/// Create an error boundary that catches child rendering errors.
/// Shows a fallback widget when an error occurs.
fn ErrorBoundary(children: array<int>) int {
    val id = __gui_error_boundary_create();
    for val child in children {
        __gui_widget_add_child(id, child);
    }
    return id;
}

/// Create an error boundary with a fallback widget.
fn ErrorBoundaryWithFallback(fallbackId: int, children: array<int>) int {
    val id = __gui_error_boundary_create();
    __gui_error_boundary_set_fallback(id, fallbackId);
    for val child in children {
        __gui_widget_add_child(id, child);
    }
    return id;
}

/// Set the error callback for an error boundary.
/// Callback: fn(message: string) void
fn onError(id: int, callback: any) void {
    __gui_error_boundary_set_on_error(id, callback);
}

/// Manually trigger an error on an error boundary.
fn triggerError(id: int, message: string) void {
    __gui_error_boundary_set_error(id, message);
}

/// Reset an error boundary to its normal state.
fn resetError(id: int) void {
    __gui_error_boundary_reset(id);
}

/// Check if an error boundary currently has an error.
fn hasError(id: int) bool {
    return __gui_error_boundary_has_error(id);
}

// ============================================================
// Phase 8.5 — MediaQuery / Responsive
// ============================================================

/// Get the current window width.
fn getWindowWidth() float {
    return __gui_media_query_width();
}

/// Get the current window height.
fn getWindowHeight() float {
    return __gui_media_query_height();
}

/// Get the current orientation: "portrait" or "landscape".
fn getOrientation() string {
    return __gui_media_query_orientation();
}

/// Get the current breakpoint: "mobile", "tablet", or "desktop".
fn getBreakpoint() string {
    return __gui_media_query_breakpoint();
}

/// Create a responsive widget that shows different content based on screen size.
/// Pass builder functions for each breakpoint.
fn Responsive(mobileBuilder: any, tabletBuilder: any, desktopBuilder: any) int {
    val id = __gui_responsive_create();
    __gui_responsive_set_mobile(id, mobileBuilder);
    __gui_responsive_set_tablet(id, tabletBuilder);
    __gui_responsive_set_desktop(id, desktopBuilder);
    return id;
}

/// Create a responsive widget with only mobile and desktop builders.
/// Tablet falls back to desktop.
fn ResponsiveMD(mobileBuilder: any, desktopBuilder: any) int {
    val id = __gui_responsive_create();
    __gui_responsive_set_mobile(id, mobileBuilder);
    __gui_responsive_set_desktop(id, desktopBuilder);
    return id;
}

// ============================================================
// Phase 9.2 — Async Widget Support
// ============================================================

/// Create a FutureBuilder that shows different widgets based on async state.
/// Pass widget IDs for loading, success, and error states.
fn FutureBuilder(loadingId: int, successId: int, errorId: int) int {
    val id = __gui_future_builder_create();
    __gui_future_builder_set_loading(id, loadingId);
    __gui_future_builder_set_success(id, successId);
    __gui_future_builder_set_error(id, errorId);
    return id;
}

/// Set the async state of a FutureBuilder: "loading", "success", or "error".
fn setAsyncState(id: int, state: string) void {
    __gui_future_builder_set_state(id, state);
}

/// Get the current async state of a FutureBuilder.
fn getAsyncState(id: int) string {
    return __gui_future_builder_get_state(id);
}

/// Create a Suspense widget that shows a fallback until content is ready.
fn Suspense(fallbackId: int, children: array<int>) int {
    val id = __gui_suspense_create();
    __gui_suspense_set_fallback(id, fallbackId);
    for val child in children {
        __gui_widget_add_child(id, child);
    }
    return id;
}

/// Set whether a Suspense widget's content is ready to show.
fn setSuspenseReady(id: int, ready: bool) void {
    __gui_suspense_set_ready(id, ready);
}

// ============================================================
// Phase 9.3 — Transition Animations
// ============================================================

/// Create an animated container that smoothly transitions size and color.
fn AnimatedContainer(duration: float, children: array<int>) int {
    val id = __gui_animated_container_create(duration);
    return addChildren(id, children);
}

/// Animate the container width to a target value.
fn animateWidth(id: int, width: float) void {
    __gui_animated_container_set_target_width(id, width);
}

/// Animate the container height to a target value.
fn animateHeight(id: int, height: float) void {
    __gui_animated_container_set_target_height(id, height);
}

/// Create a fade transition wrapper.
fn FadeTransition(duration: float, children: array<int>) int {
    val id = __gui_fade_transition_create(duration);
    return addChildren(id, children);
}

/// Fade the widget in (opacity 0 -> 1).
fn fadeIn(id: int) void {
    __gui_fade_transition_fade_in(id);
}

/// Fade the widget out (opacity 1 -> 0).
fn fadeOut(id: int) void {
    __gui_fade_transition_fade_out(id);
}

/// Create a slide transition wrapper.
/// Direction: "left", "right", "up", "down"
fn SlideTransition(direction: string, duration: float, children: array<int>) int {
    val id = __gui_slide_transition_create(direction, duration);
    return addChildren(id, children);
}

/// Slide the widget in from off-screen.
fn slideIn(id: int) void {
    __gui_slide_transition_slide_in(id);
}

/// Slide the widget out off-screen.
fn slideOut(id: int) void {
    __gui_slide_transition_slide_out(id);
}

/// Create a scale transition wrapper.
fn ScaleTransition(duration: float, children: array<int>) int {
    val id = __gui_scale_transition_create(duration);
    return addChildren(id, children);
}

/// Scale the widget in (0 -> 1).
fn scaleIn(id: int) void {
    __gui_scale_transition_scale_in(id);
}

/// Scale the widget out (1 -> 0).
fn scaleOut(id: int) void {
    __gui_scale_transition_scale_out(id);
}

// ============================================================
// Cleanup
// ============================================================

/// Destroy a single widget.
fn destroy(id: int) void {
    __gui_destroy_widget(id);
}

/// Destroy all widgets and the app.
fn destroyAll() void {
    __gui_destroy_all();
}
