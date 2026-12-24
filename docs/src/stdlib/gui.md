---
title: gui
---

# Package: gui

## Functions

### `__gui_app_create(title: string, width: int, height: int) bool`

*Native function*

GUI module for Stratos — native widgets rendered with SDL2/Skia. 

Usage (unqualified — recommended): use gui; val app = App("My App", 800, 600); app.root(Center([Text("Hello, GUI!")])); app.run(); 

Usage (qualified): use gui; val app = gui.App("My App", 800, 600); app.root(gui.Center([gui.Text("Hello, GUI!")])); app.run(); 

**Source:** [std/gui/init.st:22](std/gui/init.st#L22)

---

### `__gui_app_run() bool`

*Native function*

**Source:** [std/gui/init.st:23](std/gui/init.st#L23)

---

### `__gui_app_quit() bool`

*Native function*

**Source:** [std/gui/init.st:24](std/gui/init.st#L24)

---

### `__gui_app_set_root(widgetId: int) bool`

*Native function*

**Source:** [std/gui/init.st:25](std/gui/init.st#L25)

---

### `__gui_app_set_theme(theme: string) bool`

*Native function*

**Source:** [std/gui/init.st:26](std/gui/init.st#L26)

---

### `__gui_app_set_fps(fps: int) bool`

*Native function*

**Source:** [std/gui/init.st:27](std/gui/init.st#L27)

---

### `__gui_text_create(text: string) int`

*Native function*

**Source:** [std/gui/init.st:30](std/gui/init.st#L30)

---

### `__gui_text_set_content(id: int, text: string) bool`

*Native function*

**Source:** [std/gui/init.st:31](std/gui/init.st#L31)

---

### `__gui_text_set_font_size(id: int, size: float) bool`

*Native function*

**Source:** [std/gui/init.st:32](std/gui/init.st#L32)

---

### `__gui_text_set_color(id: int, r: int, g: int, b: int) bool`

*Native function*

**Source:** [std/gui/init.st:33](std/gui/init.st#L33)

---

### `__gui_text_set_bold(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:34](std/gui/init.st#L34)

---

### `__gui_text_set_align(id: int, align: string) bool`

*Native function*

**Source:** [std/gui/init.st:35](std/gui/init.st#L35)

---

### `__gui_text_set_weight(id: int, weight: string) bool`

*Native function*

**Source:** [std/gui/init.st:36](std/gui/init.st#L36)

---

### `__gui_text_set_italic(id: int, italic: bool) bool`

*Native function*

**Source:** [std/gui/init.st:37](std/gui/init.st#L37)

---

### `__gui_text_set_font_family(id: int, family: string) bool`

*Native function*

**Source:** [std/gui/init.st:38](std/gui/init.st#L38)

---

### `__gui_widget_set_font_size(id: int, size: float) bool`

*Native function*

**Source:** [std/gui/init.st:41](std/gui/init.st#L41)

---

### `__gui_widget_set_text_color(id: int, r: int, g: int, b: int) bool`

*Native function*

**Source:** [std/gui/init.st:42](std/gui/init.st#L42)

---

### `__gui_widget_set_font_weight(id: int, weight: string) bool`

*Native function*

**Source:** [std/gui/init.st:43](std/gui/init.st#L43)

---

### `__gui_widget_set_font_family(id: int, family: string) bool`

*Native function*

**Source:** [std/gui/init.st:44](std/gui/init.st#L44)

---

### `__gui_widget_set_italic(id: int, italic: bool) bool`

*Native function*

**Source:** [std/gui/init.st:45](std/gui/init.st#L45)

---

### `__gui_button_create(label: string) int`

*Native function*

**Source:** [std/gui/init.st:47](std/gui/init.st#L47)

---

### `__gui_button_set_color(id: int, r: int, g: int, b: int) bool`

*Native function*

**Source:** [std/gui/init.st:48](std/gui/init.st#L48)

---

### `__gui_box_create() int`

*Native function*

**Source:** [std/gui/init.st:50](std/gui/init.st#L50)

---

### `__gui_image_create(path: string) int`

*Native function*

**Source:** [std/gui/init.st:51](std/gui/init.st#L51)

---

### `__gui_textfield_create(placeholder: string) int`

*Native function*

**Source:** [std/gui/init.st:53](std/gui/init.st#L53)

---

### `__gui_textfield_get_value(id: int) string`

*Native function*

**Source:** [std/gui/init.st:54](std/gui/init.st#L54)

---

### `__gui_textfield_set_value(id: int, value: string) bool`

*Native function*

**Source:** [std/gui/init.st:55](std/gui/init.st#L55)

---

### `__gui_textarea_create(placeholder: string) int`

*Native function*

**Source:** [std/gui/init.st:57](std/gui/init.st#L57)

---

### `__gui_textarea_get_value(id: int) string`

*Native function*

**Source:** [std/gui/init.st:58](std/gui/init.st#L58)

---

### `__gui_textarea_set_value(id: int, value: string) bool`

*Native function*

**Source:** [std/gui/init.st:59](std/gui/init.st#L59)

---

### `__gui_checkbox_create(label: string) int`

*Native function*

**Source:** [std/gui/init.st:61](std/gui/init.st#L61)

---

### `__gui_checkbox_is_checked(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:62](std/gui/init.st#L62)

---

### `__gui_radiobutton_create(label: string, group: string) int`

*Native function*

**Source:** [std/gui/init.st:64](std/gui/init.st#L64)

---

### `__gui_radiobutton_is_selected(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:65](std/gui/init.st#L65)

---

### `__gui_dropdown_create(placeholder: string) int`

*Native function*

**Source:** [std/gui/init.st:67](std/gui/init.st#L67)

---

### `__gui_dropdown_add_item(id: int, item: string) bool`

*Native function*

**Source:** [std/gui/init.st:68](std/gui/init.st#L68)

---

### `__gui_dropdown_get_selected(id: int) string`

*Native function*

**Source:** [std/gui/init.st:69](std/gui/init.st#L69)

---

### `__gui_dropdown_get_selected_index(id: int) int`

*Native function*

**Source:** [std/gui/init.st:70](std/gui/init.st#L70)

---

### `__gui_dropdown_set_selected(id: int, index: int) bool`

*Native function*

**Source:** [std/gui/init.st:71](std/gui/init.st#L71)

---

### `__gui_icon_create(icon: string, size: float) int`

*Native function*

**Source:** [std/gui/init.st:73](std/gui/init.st#L73)

---

### `__gui_icon_set_color(id: int, r: int, g: int, b: int) bool`

*Native function*

**Source:** [std/gui/init.st:74](std/gui/init.st#L74)

---

### `__gui_slider_create(min: float, max: float) int`

*Native function*

**Source:** [std/gui/init.st:76](std/gui/init.st#L76)

---

### `__gui_slider_get_value(id: int) float`

*Native function*

**Source:** [std/gui/init.st:77](std/gui/init.st#L77)

---

### `__gui_switch_create() int`

*Native function*

**Source:** [std/gui/init.st:79](std/gui/init.st#L79)

---

### `__gui_switch_is_on(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:80](std/gui/init.st#L80)

---

### `__gui_appbar_create(title: string) int`

*Native function*

**Source:** [std/gui/init.st:82](std/gui/init.st#L82)

---

### `__gui_dialog_create(title: string) int`

*Native function*

**Source:** [std/gui/init.st:84](std/gui/init.st#L84)

---

### `__gui_dialog_open(id: int, open: bool) bool`

*Native function*

**Source:** [std/gui/init.st:85](std/gui/init.st#L85)

---

### `__gui_drawer_create(width: float) int`

*Native function*

**Source:** [std/gui/init.st:87](std/gui/init.st#L87)

---

### `__gui_drawer_open(id: int, open: bool) bool`

*Native function*

**Source:** [std/gui/init.st:88](std/gui/init.st#L88)

---

### `__gui_drawer_is_open(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:89](std/gui/init.st#L89)

---

### `__gui_tabbar_create() int`

*Native function*

**Source:** [std/gui/init.st:91](std/gui/init.st#L91)

---

### `__gui_tabbar_add_tab(id: int, label: string) bool`

*Native function*

**Source:** [std/gui/init.st:92](std/gui/init.st#L92)

---

### `__gui_tabbar_get_active(id: int) int`

*Native function*

**Source:** [std/gui/init.st:93](std/gui/init.st#L93)

---

### `__gui_tabbar_set_active(id: int, index: int) bool`

*Native function*

**Source:** [std/gui/init.st:94](std/gui/init.st#L94)

---

### `__gui_menu_create() int`

*Native function*

**Source:** [std/gui/init.st:96](std/gui/init.st#L96)

---

### `__gui_menu_add_item(id: int, label: string) bool`

*Native function*

**Source:** [std/gui/init.st:97](std/gui/init.st#L97)

---

### `__gui_menu_add_separator(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:98](std/gui/init.st#L98)

---

### `__gui_menu_show(id: int, x: float, y: float) bool`

*Native function*

**Source:** [std/gui/init.st:99](std/gui/init.st#L99)

---

### `__gui_menu_hide(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:100](std/gui/init.st#L100)

---

### `__gui_padding_create(all: float) int`

*Native function*

**Source:** [std/gui/init.st:102](std/gui/init.st#L102)

---

### `__gui_row_create(spacing: float) int`

*Native function*

**Source:** [std/gui/init.st:105](std/gui/init.st#L105)

---

### `__gui_row_set_alignment(id: int, main: string, cross: string) bool`

*Native function*

**Source:** [std/gui/init.st:106](std/gui/init.st#L106)

---

### `__gui_column_create(spacing: float) int`

*Native function*

**Source:** [std/gui/init.st:107](std/gui/init.st#L107)

---

### `__gui_column_set_alignment(id: int, main: string, cross: string) bool`

*Native function*

**Source:** [std/gui/init.st:108](std/gui/init.st#L108)

---

### `__gui_stack_create() int`

*Native function*

**Source:** [std/gui/init.st:109](std/gui/init.st#L109)

---

### `__gui_center_create() int`

*Native function*

**Source:** [std/gui/init.st:110](std/gui/init.st#L110)

---

### `__gui_spacer_create(size: float) int`

*Native function*

**Source:** [std/gui/init.st:111](std/gui/init.st#L111)

---

### `__gui_scrollview_create() int`

*Native function*

**Source:** [std/gui/init.st:112](std/gui/init.st#L112)

---

### `__gui_grid_create(columns: int, spacing: float) int`

*Native function*

**Source:** [std/gui/init.st:113](std/gui/init.st#L113)

---

### `__gui_widget_add_child(parentId: int, childId: int) bool`

*Native function*

**Source:** [std/gui/init.st:116](std/gui/init.st#L116)

---

### `__gui_widget_set_size(id: int, width: float, height: float) bool`

*Native function*

**Source:** [std/gui/init.st:117](std/gui/init.st#L117)

---

### `__gui_widget_set_padding(id: int, all: float) bool`

*Native function*

**Source:** [std/gui/init.st:118](std/gui/init.st#L118)

---

### `__gui_widget_set_margin(id: int, all: float) bool`

*Native function*

**Source:** [std/gui/init.st:119](std/gui/init.st#L119)

---

### `__gui_widget_set_background(id: int, r: int, g: int, b: int) bool`

*Native function*

**Source:** [std/gui/init.st:120](std/gui/init.st#L120)

---

### `__gui_widget_set_border(id: int, width: float, r: int, g: int, b: int) bool`

*Native function*

**Source:** [std/gui/init.st:121](std/gui/init.st#L121)

---

### `__gui_widget_set_border_radius(id: int, radius: float) bool`

*Native function*

**Source:** [std/gui/init.st:122](std/gui/init.st#L122)

---

### `__gui_widget_set_shadow(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:123](std/gui/init.st#L123)

---

### `__gui_widget_set_visible(id: int, visible: bool) bool`

*Native function*

**Source:** [std/gui/init.st:124](std/gui/init.st#L124)

---

### `__gui_widget_set_enabled(id: int, enabled: bool) bool`

*Native function*

**Source:** [std/gui/init.st:125](std/gui/init.st#L125)

---

### `__gui_widget_set_flex(id: int, flex: float) bool`

*Native function*

**Source:** [std/gui/init.st:126](std/gui/init.st#L126)

---

### `__gui_widget_set_opacity(id: int, opacity: float) bool`

*Native function*

**Source:** [std/gui/init.st:127](std/gui/init.st#L127)

---

### `__gui_widget_set_onclick(id: int, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:130](std/gui/init.st#L130)

---

### `__gui_widget_set_onchange(id: int, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:131](std/gui/init.st#L131)

---

### `__gui_widget_set_onsubmit(id: int, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:132](std/gui/init.st#L132)

---

### `__gui_widget_set_onmouseenter(id: int, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:133](std/gui/init.st#L133)

---

### `__gui_widget_set_onmouseleave(id: int, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:134](std/gui/init.st#L134)

---

### `__gui_widget_set_onkeypress(id: int, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:135](std/gui/init.st#L135)

---

### `__gui_state_create(initial: any) int`

*Native function*

**Source:** [std/gui/init.st:138](std/gui/init.st#L138)

---

### `__gui_state_get(id: int) any`

*Native function*

**Source:** [std/gui/init.st:139](std/gui/init.st#L139)

---

### `__gui_state_set(id: int, value: any) bool`

*Native function*

**Source:** [std/gui/init.st:140](std/gui/init.st#L140)

---

### `__gui_state_watch(stateId: int, callbackId: int) bool`

*Native function*

**Source:** [std/gui/init.st:141](std/gui/init.st#L141)

---

### `__gui_signal_create(initial: any) int`

*Native function*

**Source:** [std/gui/init.st:144](std/gui/init.st#L144)

---

### `__gui_signal_get(id: int) any`

*Native function*

**Source:** [std/gui/init.st:145](std/gui/init.st#L145)

---

### `__gui_signal_set(id: int, value: any) bool`

*Native function*

**Source:** [std/gui/init.st:146](std/gui/init.st#L146)

---

### `__gui_signal_peek(id: int) any`

*Native function*

**Source:** [std/gui/init.st:147](std/gui/init.st#L147)

---

### `__gui_signal_bind_text(signalId: int, widgetId: int, closure: any) bool`

*Native function*

**Source:** [std/gui/init.st:148](std/gui/init.st#L148)

---

### `__gui_set_click_closure(widgetId: int, closure: any) bool`

*Native function*

**Source:** [std/gui/init.st:149](std/gui/init.st#L149)

---

### `__gui_set_change_closure(widgetId: int, closure: any) bool`

*Native function*

**Source:** [std/gui/init.st:150](std/gui/init.st#L150)

---

### `__gui_anim_create(from: float, to: float, duration: float, easing: string) int`

*Native function*

**Source:** [std/gui/init.st:153](std/gui/init.st#L153)

---

### `__gui_anim_start(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:154](std/gui/init.st#L154)

---

### `__gui_anim_stop(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:155](std/gui/init.st#L155)

---

### `__gui_anim_reset(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:156](std/gui/init.st#L156)

---

### `__gui_anim_get_value(id: int) float`

*Native function*

**Source:** [std/gui/init.st:157](std/gui/init.st#L157)

---

### `__gui_anim_is_running(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:158](std/gui/init.st#L158)

---

### `__gui_anim_destroy(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:159](std/gui/init.st#L159)

---

### `__gui_effect_create(closure: any) int`

*Native function*

**Source:** [std/gui/init.st:160](std/gui/init.st#L160)

---

### `__gui_effect_dispose(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:161](std/gui/init.st#L161)

---

### `__gui_computed_create(closure: any) int`

*Native function*

**Source:** [std/gui/init.st:162](std/gui/init.st#L162)

---

### `__gui_computed_get(id: int) any`

*Native function*

**Source:** [std/gui/init.st:163](std/gui/init.st#L163)

---

### `__gui_batch(closure: any) bool`

*Native function*

**Source:** [std/gui/init.st:164](std/gui/init.st#L164)

---

### `__gui_untrack(closure: any) any`

*Native function*

**Source:** [std/gui/init.st:165](std/gui/init.st#L165)

---

### `__gui_on_cleanup(closure: any) bool`

*Native function*

**Source:** [std/gui/init.st:166](std/gui/init.st#L166)

---

### `__gui_router_create() int`

*Native function*

**Source:** [std/gui/init.st:169](std/gui/init.st#L169)

---

### `__gui_router_add_route(routerId: int, path: string, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:170](std/gui/init.st#L170)

---

### `__gui_router_add_guard(routerId: int, path: string, guardFn: any) bool`

*Native function*

**Source:** [std/gui/init.st:171](std/gui/init.st#L171)

---

### `__gui_router_set_not_found(routerId: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:172](std/gui/init.st#L172)

---

### `__gui_router_navigate(routerId: int, path: string) bool`

*Native function*

**Source:** [std/gui/init.st:173](std/gui/init.st#L173)

---

### `__gui_router_back(routerId: int) bool`

*Native function*

**Source:** [std/gui/init.st:174](std/gui/init.st#L174)

---

### `__gui_router_forward(routerId: int) bool`

*Native function*

**Source:** [std/gui/init.st:175](std/gui/init.st#L175)

---

### `__gui_router_replace(routerId: int, path: string) bool`

*Native function*

**Source:** [std/gui/init.st:176](std/gui/init.st#L176)

---

### `__gui_router_get_param(routerId: int, name: string) string`

*Native function*

**Source:** [std/gui/init.st:177](std/gui/init.st#L177)

---

### `__gui_router_get_query(routerId: int, name: string) string`

*Native function*

**Source:** [std/gui/init.st:178](std/gui/init.st#L178)

---

### `__gui_router_get_path(routerId: int) string`

*Native function*

**Source:** [std/gui/init.st:179](std/gui/init.st#L179)

---

### `__gui_router_get_widget(routerId: int) int`

*Native function*

**Source:** [std/gui/init.st:180](std/gui/init.st#L180)

---

### `__gui_store_create() int`

*Native function*

**Source:** [std/gui/init.st:183](std/gui/init.st#L183)

---

### `__gui_store_get(id: int, key: string) any`

*Native function*

**Source:** [std/gui/init.st:184](std/gui/init.st#L184)

---

### `__gui_store_set(id: int, key: string, value: any) bool`

*Native function*

**Source:** [std/gui/init.st:185](std/gui/init.st#L185)

---

### `__gui_store_subscribe(id: int, key: string, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:186](std/gui/init.st#L186)

---

### `__gui_store_unsubscribe(subscriptionId: int) bool`

*Native function*

**Source:** [std/gui/init.st:187](std/gui/init.st#L187)

---

### `__gui_context_create(name: string, defaultValue: any) int`

*Native function*

**Source:** [std/gui/init.st:190](std/gui/init.st#L190)

---

### `__gui_context_provide(contextId: int, value: any) bool`

*Native function*

**Source:** [std/gui/init.st:191](std/gui/init.st#L191)

---

### `__gui_context_consume(contextId: int) any`

*Native function*

**Source:** [std/gui/init.st:192](std/gui/init.st#L192)

---

### `__gui_lifecycle_on_mount(widgetId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:195](std/gui/init.st#L195)

---

### `__gui_lifecycle_on_destroy(widgetId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:196](std/gui/init.st#L196)

---

### `__gui_lifecycle_on_update(widgetId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:197](std/gui/init.st#L197)

---

### `__gui_lifecycle_trigger_mount(widgetId: int) bool`

*Native function*

**Source:** [std/gui/init.st:198](std/gui/init.st#L198)

---

### `__gui_lifecycle_trigger_destroy(widgetId: int) bool`

*Native function*

**Source:** [std/gui/init.st:199](std/gui/init.st#L199)

---

### `__gui_card_create(elevation: float) int`

*Native function*

**Source:** [std/gui/init.st:202](std/gui/init.st#L202)

---

### `__gui_divider_create(vertical: bool, thickness: float) int`

*Native function*

**Source:** [std/gui/init.st:203](std/gui/init.st#L203)

---

### `__gui_badge_create(label: string) int`

*Native function*

**Source:** [std/gui/init.st:204](std/gui/init.st#L204)

---

### `__gui_badge_set_label(id: int, label: string) bool`

*Native function*

**Source:** [std/gui/init.st:205](std/gui/init.st#L205)

---

### `__gui_tooltip_create(message: string) int`

*Native function*

**Source:** [std/gui/init.st:206](std/gui/init.st#L206)

---

### `__gui_chip_create(label: string) int`

*Native function*

**Source:** [std/gui/init.st:207](std/gui/init.st#L207)

---

### `__gui_chip_set_selected(id: int, selected: bool) bool`

*Native function*

**Source:** [std/gui/init.st:208](std/gui/init.st#L208)

---

### `__gui_chip_is_selected(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:209](std/gui/init.st#L209)

---

### `__gui_fab_create(icon: string) int`

*Native function*

**Source:** [std/gui/init.st:210](std/gui/init.st#L210)

---

### `__gui_progressbar_create(value: float) int`

*Native function*

**Source:** [std/gui/init.st:211](std/gui/init.st#L211)

---

### `__gui_progressbar_set_value(id: int, value: float) bool`

*Native function*

**Source:** [std/gui/init.st:212](std/gui/init.st#L212)

---

### `__gui_progressbar_set_indeterminate(id: int, indeterminate: bool) bool`

*Native function*

**Source:** [std/gui/init.st:213](std/gui/init.st#L213)

---

### `__gui_circular_progress_create(value: float) int`

*Native function*

**Source:** [std/gui/init.st:214](std/gui/init.st#L214)

---

### `__gui_circular_progress_set_value(id: int, value: float) bool`

*Native function*

**Source:** [std/gui/init.st:215](std/gui/init.st#L215)

---

### `__gui_snackbar_create(message: string) int`

*Native function*

**Source:** [std/gui/init.st:216](std/gui/init.st#L216)

---

### `__gui_snackbar_show(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:217](std/gui/init.st#L217)

---

### `__gui_snackbar_hide(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:218](std/gui/init.st#L218)

---

### `__gui_snackbar_set_message(id: int, message: string) bool`

*Native function*

**Source:** [std/gui/init.st:219](std/gui/init.st#L219)

---

### `__gui_wrap_create(spacing: float, runSpacing: float) int`

*Native function*

**Source:** [std/gui/init.st:220](std/gui/init.st#L220)

---

### `__gui_expansion_panel_create(title: string) int`

*Native function*

**Source:** [std/gui/init.st:221](std/gui/init.st#L221)

---

### `__gui_expansion_panel_set_expanded(id: int, expanded: bool) bool`

*Native function*

**Source:** [std/gui/init.st:222](std/gui/init.st#L222)

---

### `__gui_expansion_panel_is_expanded(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:223](std/gui/init.st#L223)

---

### `__gui_scaffold_create() int`

*Native function*

**Source:** [std/gui/init.st:224](std/gui/init.st#L224)

---

### `__gui_scaffold_set_appbar(scaffoldId: int, appbarId: int) bool`

*Native function*

**Source:** [std/gui/init.st:225](std/gui/init.st#L225)

---

### `__gui_scaffold_set_body(scaffoldId: int, bodyId: int) bool`

*Native function*

**Source:** [std/gui/init.st:226](std/gui/init.st#L226)

---

### `__gui_scaffold_set_fab(scaffoldId: int, fabId: int) bool`

*Native function*

**Source:** [std/gui/init.st:227](std/gui/init.st#L227)

---

### `__gui_bottomnav_create() int`

*Native function*

**Source:** [std/gui/init.st:228](std/gui/init.st#L228)

---

### `__gui_bottomnav_add_item(id: int, icon: string, label: string) bool`

*Native function*

**Source:** [std/gui/init.st:229](std/gui/init.st#L229)

---

### `__gui_bottomnav_get_active(id: int) int`

*Native function*

**Source:** [std/gui/init.st:230](std/gui/init.st#L230)

---

### `__gui_bottomnav_set_active(id: int, index: int) bool`

*Native function*

**Source:** [std/gui/init.st:231](std/gui/init.st#L231)

---

### `__gui_form_create() int`

*Native function*

**Source:** [std/gui/init.st:234](std/gui/init.st#L234)

---

### `__gui_form_add_field(formId: int, name: string, fieldId: int) bool`

*Native function*

**Source:** [std/gui/init.st:235](std/gui/init.st#L235)

---

### `__gui_form_validate(formId: int) bool`

*Native function*

**Source:** [std/gui/init.st:236](std/gui/init.st#L236)

---

### `__gui_form_reset(formId: int) bool`

*Native function*

**Source:** [std/gui/init.st:237](std/gui/init.st#L237)

---

### `__gui_form_submit(formId: int) bool`

*Native function*

**Source:** [std/gui/init.st:238](std/gui/init.st#L238)

---

### `__gui_form_set_onsubmit(formId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:239](std/gui/init.st#L239)

---

### `__gui_formfield_create(label: string, inputId: int) int`

*Native function*

**Source:** [std/gui/init.st:240](std/gui/init.st#L240)

---

### `__gui_formfield_add_required(fieldId: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:241](std/gui/init.st#L241)

---

### `__gui_formfield_add_min_length(fieldId: int, minLen: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:242](std/gui/init.st#L242)

---

### `__gui_formfield_add_max_length(fieldId: int, maxLen: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:243](std/gui/init.st#L243)

---

### `__gui_formfield_add_email(fieldId: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:244](std/gui/init.st#L244)

---

### `__gui_formfield_get_error(fieldId: int) string`

*Native function*

**Source:** [std/gui/init.st:245](std/gui/init.st#L245)

---

### `__gui_gesture_detector_create() int`

*Native function*

**Source:** [std/gui/init.st:248](std/gui/init.st#L248)

---

### `__gui_gesture_set_on_double_tap(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:249](std/gui/init.st#L249)

---

### `__gui_gesture_set_on_long_press(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:250](std/gui/init.st#L250)

---

### `__gui_gesture_set_on_drag_start(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:251](std/gui/init.st#L251)

---

### `__gui_gesture_set_on_drag(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:252](std/gui/init.st#L252)

---

### `__gui_gesture_set_on_drag_end(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:253](std/gui/init.st#L253)

---

### `__gui_gesture_set_on_swipe(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:254](std/gui/init.st#L254)

---

### `__gui_error_boundary_create() int`

*Native function*

**Source:** [std/gui/init.st:257](std/gui/init.st#L257)

---

### `__gui_error_boundary_set_fallback(id: int, fallbackId: int) bool`

*Native function*

**Source:** [std/gui/init.st:258](std/gui/init.st#L258)

---

### `__gui_error_boundary_set_on_error(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:259](std/gui/init.st#L259)

---

### `__gui_error_boundary_set_error(id: int, message: string) bool`

*Native function*

**Source:** [std/gui/init.st:260](std/gui/init.st#L260)

---

### `__gui_error_boundary_reset(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:261](std/gui/init.st#L261)

---

### `__gui_error_boundary_has_error(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:262](std/gui/init.st#L262)

---

### `__gui_media_query_width() float`

*Native function*

**Source:** [std/gui/init.st:265](std/gui/init.st#L265)

---

### `__gui_media_query_height() float`

*Native function*

**Source:** [std/gui/init.st:266](std/gui/init.st#L266)

---

### `__gui_media_query_orientation() string`

*Native function*

**Source:** [std/gui/init.st:267](std/gui/init.st#L267)

---

### `__gui_media_query_breakpoint() string`

*Native function*

**Source:** [std/gui/init.st:268](std/gui/init.st#L268)

---

### `__gui_responsive_create() int`

*Native function*

**Source:** [std/gui/init.st:269](std/gui/init.st#L269)

---

### `__gui_responsive_set_mobile(id: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:270](std/gui/init.st#L270)

---

### `__gui_responsive_set_tablet(id: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:271](std/gui/init.st#L271)

---

### `__gui_responsive_set_desktop(id: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:272](std/gui/init.st#L272)

---

### `__gui_future_builder_create() int`

*Native function*

**Source:** [std/gui/init.st:275](std/gui/init.st#L275)

---

### `__gui_future_builder_set_loading(id: int, loadingId: int) bool`

*Native function*

**Source:** [std/gui/init.st:276](std/gui/init.st#L276)

---

### `__gui_future_builder_set_success(id: int, successId: int) bool`

*Native function*

**Source:** [std/gui/init.st:277](std/gui/init.st#L277)

---

### `__gui_future_builder_set_error(id: int, errorId: int) bool`

*Native function*

**Source:** [std/gui/init.st:278](std/gui/init.st#L278)

---

### `__gui_future_builder_set_state(id: int, state: string) bool`

*Native function*

**Source:** [std/gui/init.st:279](std/gui/init.st#L279)

---

### `__gui_future_builder_get_state(id: int) string`

*Native function*

**Source:** [std/gui/init.st:280](std/gui/init.st#L280)

---

### `__gui_suspense_create() int`

*Native function*

**Source:** [std/gui/init.st:281](std/gui/init.st#L281)

---

### `__gui_suspense_set_fallback(id: int, fallbackId: int) bool`

*Native function*

**Source:** [std/gui/init.st:282](std/gui/init.st#L282)

---

### `__gui_suspense_set_ready(id: int, ready: bool) bool`

*Native function*

**Source:** [std/gui/init.st:283](std/gui/init.st#L283)

---

### `__gui_animated_container_create(duration: float) int`

*Native function*

**Source:** [std/gui/init.st:286](std/gui/init.st#L286)

---

### `__gui_animated_container_set_target_width(id: int, width: float) bool`

*Native function*

**Source:** [std/gui/init.st:287](std/gui/init.st#L287)

---

### `__gui_animated_container_set_target_height(id: int, height: float) bool`

*Native function*

**Source:** [std/gui/init.st:288](std/gui/init.st#L288)

---

### `__gui_fade_transition_create(duration: float) int`

*Native function*

**Source:** [std/gui/init.st:289](std/gui/init.st#L289)

---

### `__gui_fade_transition_fade_in(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:290](std/gui/init.st#L290)

---

### `__gui_fade_transition_fade_out(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:291](std/gui/init.st#L291)

---

### `__gui_slide_transition_create(direction: string, duration: float) int`

*Native function*

**Source:** [std/gui/init.st:292](std/gui/init.st#L292)

---

### `__gui_slide_transition_slide_in(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:293](std/gui/init.st#L293)

---

### `__gui_slide_transition_slide_out(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:294](std/gui/init.st#L294)

---

### `__gui_scale_transition_create(duration: float) int`

*Native function*

**Source:** [std/gui/init.st:295](std/gui/init.st#L295)

---

### `__gui_scale_transition_scale_in(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:296](std/gui/init.st#L296)

---

### `__gui_scale_transition_scale_out(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:297](std/gui/init.st#L297)

---

### `__gui_destroy_widget(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:299](std/gui/init.st#L299)

---

### `__gui_destroy_all() bool`

*Native function*

**Source:** [std/gui/init.st:300](std/gui/init.st#L300)

---

### `__gui_font_register_file(family: string, path: string, variant: string) bool`

*Native function*

**Source:** [std/gui/init.st:303](std/gui/init.st#L303)

---

### `__gui_font_register_url(family: string, url: string, variant: string) bool`

*Native function*

**Source:** [std/gui/init.st:304](std/gui/init.st#L304)

---

### `__gui_font_set_default(family: string) bool`

*Native function*

**Source:** [std/gui/init.st:305](std/gui/init.st#L305)

---

### `createEffect(closure: any) int`

Create a reactive side-effect that auto-tracks signal dependencies. Returns an effect ID that can be passed to disposeEffect(). 

Example: val name = Signal("World"); val effectId = createEffect(fn() void { println("Hello, ${name.get()}!"); }); name.set("Stratos");  // prints "Hello, Stratos!" 

**Source:** [std/gui/init.st:466](std/gui/init.st#L466)

---

### `disposeEffect(id: int) void`

Dispose (stop) a previously created effect. 

**Source:** [std/gui/init.st:471](std/gui/init.st#L471)

---

### `batch(closure: any) void`

Batch multiple signal updates — effects only run once at the end. 

Example: batch(fn() void { x.set(1); y.set(2); z.set(3); // effects that depend on x, y, z only run once here }); 

**Source:** [std/gui/init.st:484](std/gui/init.st#L484)

---

### `untrack(closure: any) any`

Read signals without tracking — the current effect won't subscribe. 

Example: createEffect(fn() void { val tracked = count.get();     // subscribes val ignored = untrack(fn() any => other.get());  // doesn't subscribe }); 

**Source:** [std/gui/init.st:495](std/gui/init.st#L495)

---

### `onCleanup(closure: any) void`

Register a cleanup function for the current effect. Runs before the effect re-executes or when disposed. 

Example: createEffect(fn() void { val timer = startTimer(); onCleanup(fn() void { stopTimer(timer); }); }); 

**Source:** [std/gui/init.st:507](std/gui/init.st#L507)

---

### `addChildren(parentId: int, children: array<int>) int`

**Source:** [std/gui/init.st:515](std/gui/init.st#L515)

---

### `Text(text: string) int`

Create a text label. 

**Source:** [std/gui/init.st:527](std/gui/init.st#L527)

---

### `StyledText(text: string, fontSize: float, r: int, g: int, b: int) int`

Create a styled text label. 

**Source:** [std/gui/init.st:532](std/gui/init.st#L532)

---

### `BoldText(text: string, fontSize: float) int`

Create bold text. 

**Source:** [std/gui/init.st:540](std/gui/init.st#L540)

---

### `Button(label: string) int`

Create a clickable button. 

**Source:** [std/gui/init.st:552](std/gui/init.st#L552)

---

### `ColoredButton(label: string, r: int, g: int, b: int) int`

Create a colored button. 

**Source:** [std/gui/init.st:557](std/gui/init.st#L557)

---

### `Box(children: array<int>) int`

Create a generic container box. 

**Source:** [std/gui/init.st:568](std/gui/init.st#L568)

---

### `Container(r: int, g: int, b: int, borderRadius: float, children: array<int>) int`

Create a styled container. 

**Source:** [std/gui/init.st:574](std/gui/init.st#L574)

---

### `Image(path: string) int`

Display an image from a file path. 

**Source:** [std/gui/init.st:586](std/gui/init.st#L586)

---

### `SizedImage(path: string, width: float, height: float) int`

Display an image with a fixed size. 

**Source:** [std/gui/init.st:591](std/gui/init.st#L591)

---

### `TextField(placeholder: string) int`

Create a single-line text input field. 

**Source:** [std/gui/init.st:602](std/gui/init.st#L602)

---

### `getTextFieldValue(id: int) string`

Get the current value of a text field. 

**Source:** [std/gui/init.st:607](std/gui/init.st#L607)

---

### `setTextFieldValue(id: int, value: string) void`

Set the value of a text field. 

**Source:** [std/gui/init.st:612](std/gui/init.st#L612)

---

### `TextArea(placeholder: string) int`

Create a multi-line text input area. 

**Source:** [std/gui/init.st:617](std/gui/init.st#L617)

---

### `getTextAreaValue(id: int) string`

Get the current value of a text area. 

**Source:** [std/gui/init.st:622](std/gui/init.st#L622)

---

### `setTextAreaValue(id: int, value: string) void`

Set the value of a text area. 

**Source:** [std/gui/init.st:627](std/gui/init.st#L627)

---

### `Checkbox(label: string) int`

Create a checkbox with a label. 

**Source:** [std/gui/init.st:632](std/gui/init.st#L632)

---

### `isChecked(id: int) bool`

Check if a checkbox is checked. 

**Source:** [std/gui/init.st:637](std/gui/init.st#L637)

---

### `RadioButton(label: string, group: string) int`

Create a radio button with a label and group name. Only one radio button per group can be selected at a time. 

**Source:** [std/gui/init.st:643](std/gui/init.st#L643)

---

### `isRadioSelected(id: int) bool`

Check if a radio button is selected. 

**Source:** [std/gui/init.st:648](std/gui/init.st#L648)

---

### `Dropdown(placeholder: string) int`

Create a dropdown/select widget. 

**Source:** [std/gui/init.st:653](std/gui/init.st#L653)

---

### `addDropdownItem(id: int, item: string) void`

Add an item to a dropdown. 

**Source:** [std/gui/init.st:658](std/gui/init.st#L658)

---

### `getDropdownSelected(id: int) string`

Get the selected item text from a dropdown. 

**Source:** [std/gui/init.st:663](std/gui/init.st#L663)

---

### `getDropdownSelectedIndex(id: int) int`

Get the selected index from a dropdown (-1 if none). 

**Source:** [std/gui/init.st:668](std/gui/init.st#L668)

---

### `setDropdownSelected(id: int, index: int) void`

Set the selected index of a dropdown. 

**Source:** [std/gui/init.st:673](std/gui/init.st#L673)

---

### `Icon(icon: string, size: float) int`

Create an icon widget (Unicode character or symbol). 

**Source:** [std/gui/init.st:678](std/gui/init.st#L678)

---

### `Slider(min: float, max: float) int`

Create a range slider. 

**Source:** [std/gui/init.st:683](std/gui/init.st#L683)

---

### `getSliderValue(id: int) float`

Get the current slider value. 

**Source:** [std/gui/init.st:688](std/gui/init.st#L688)

---

### `Switch() int`

Create a toggle switch. 

**Source:** [std/gui/init.st:693](std/gui/init.st#L693)

---

### `isSwitchOn(id: int) bool`

Check if a switch is on. 

**Source:** [std/gui/init.st:698](std/gui/init.st#L698)

---

### `Row(spacing: float, children: array<int>) int`

Arrange children in a horizontal row. 

**Source:** [std/gui/init.st:707](std/gui/init.st#L707)

---

### `AlignedRow(spacing: float, mainAlign: string, crossAlign: string, children: array<int>) int`

Create a row with alignment options. 

**Source:** [std/gui/init.st:713](std/gui/init.st#L713)

---

### `Column(spacing: float, children: array<int>) int`

Arrange children in a vertical column. 

**Source:** [std/gui/init.st:720](std/gui/init.st#L720)

---

### `AlignedColumn(spacing: float, mainAlign: string, crossAlign: string, children: array<int>) int`

Create a column with alignment options. 

**Source:** [std/gui/init.st:726](std/gui/init.st#L726)

---

### `Stack(children: array<int>) int`

Stack children on top of each other (z-axis). 

**Source:** [std/gui/init.st:733](std/gui/init.st#L733)

---

### `Center(children: array<int>) int`

Center a child widget. 

**Source:** [std/gui/init.st:739](std/gui/init.st#L739)

---

### `Padding(all: float, children: array<int>) int`

Wrap children with padding on all sides. 

**Source:** [std/gui/init.st:745](std/gui/init.st#L745)

---

### `Spacer() int`

Create flexible space between widgets. 

**Source:** [std/gui/init.st:751](std/gui/init.st#L751)

---

### `FixedSpacer(size: float) int`

Create a fixed-size spacer. 

**Source:** [std/gui/init.st:756](std/gui/init.st#L756)

---

### `ScrollView(children: array<int>) int`

Create a scrollable container. 

**Source:** [std/gui/init.st:761](std/gui/init.st#L761)

---

### `Grid(columns: int, spacing: float, children: array<int>) int`

Create a grid layout. 

**Source:** [std/gui/init.st:767](std/gui/init.st#L767)

---

### `AppBar(title: string) int`

Create a top app bar with a title. 

**Source:** [std/gui/init.st:777](std/gui/init.st#L777)

---

### `Dialog(title: string, children: array<int>) int`

Create a modal dialog. 

**Source:** [std/gui/init.st:782](std/gui/init.st#L782)

---

### `openDialog(id: int, open: bool) void`

Open or close a dialog. 

**Source:** [std/gui/init.st:788](std/gui/init.st#L788)

---

### `Drawer(width: float, children: array<int>) int`

Create a side drawer panel. 

**Source:** [std/gui/init.st:793](std/gui/init.st#L793)

---

### `openDrawer(id: int, open: bool) void`

Open or close a drawer. 

**Source:** [std/gui/init.st:799](std/gui/init.st#L799)

---

### `isDrawerOpen(id: int) bool`

Check if a drawer is open. 

**Source:** [std/gui/init.st:804](std/gui/init.st#L804)

---

### `TabBar(tabs: array<string>) int`

Create a tab bar with labeled tabs. 

**Source:** [std/gui/init.st:809](std/gui/init.st#L809)

---

### `getActiveTab(id: int) int`

Get the active tab index. 

**Source:** [std/gui/init.st:818](std/gui/init.st#L818)

---

### `setActiveTab(id: int, index: int) void`

Set the active tab index. 

**Source:** [std/gui/init.st:823](std/gui/init.st#L823)

---

### `Menu() int`

Create a context menu. 

**Source:** [std/gui/init.st:828](std/gui/init.st#L828)

---

### `addMenuItem(id: int, label: string) void`

Add a menu item. 

**Source:** [std/gui/init.st:833](std/gui/init.st#L833)

---

### `addMenuSeparator(id: int) void`

Add a separator line to a menu. 

**Source:** [std/gui/init.st:838](std/gui/init.st#L838)

---

### `showMenu(id: int, x: float, y: float) void`

Show a menu at a position. 

**Source:** [std/gui/init.st:843](std/gui/init.st#L843)

---

### `hideMenu(id: int) void`

Hide a menu. 

**Source:** [std/gui/init.st:848](std/gui/init.st#L848)

---

### `setText(id: int, text: string) void`

Update the text content of a Text widget. 

**Source:** [std/gui/init.st:857](std/gui/init.st#L857)

---

### `onClick(id: int, callback: any) void`

Set a click handler on a widget. Callback is a closure: fn() void { ... } 

**Source:** [std/gui/init.st:862](std/gui/init.st#L862)

---

### `onChange(id: int, callback: any) void`

Set a change handler on a text input or dropdown. 

**Source:** [std/gui/init.st:867](std/gui/init.st#L867)

---

### `bindClick(id: int, handler: any) void`

What STUI's `onClick={...}` becomes: the handler runs when the widget is clicked. 

**Source:** [std/gui/init.st:872](std/gui/init.st#L872)

---

### `bindChange(id: int, handler: any) void`

What STUI's `onChange={...}` becomes: the handler runs when the widget's value changes. 

**Source:** [std/gui/init.st:877](std/gui/init.st#L877)

---

### `bindText(id: int, format: any) int`

Keeps a text widget showing what `format()` returns: the text is set now, and again whenever a State or Signal that `format` reads changes. Returns the effect's ID (for disposeEffect). STUI uses it for a Text that shows state: "Count: ${count}". 

**Source:** [std/gui/init.st:884](std/gui/init.st#L884)

---

### `onSubmit(id: int, callback: any) void`

Set a submit handler on a text field. 

**Source:** [std/gui/init.st:891](std/gui/init.st#L891)

---

### `onMouseEnter(id: int, callback: any) void`

Set a mouse enter handler. 

**Source:** [std/gui/init.st:896](std/gui/init.st#L896)

---

### `onMouseLeave(id: int, callback: any) void`

Set a mouse leave handler. 

**Source:** [std/gui/init.st:901](std/gui/init.st#L901)

---

### `onKeyPress(id: int, callback: any) void`

Set a key press handler. 

**Source:** [std/gui/init.st:906](std/gui/init.st#L906)

---

### `setFontSize(id: int, size: float) void`

Set font size on any widget (Text, Button, etc.). 

**Source:** [std/gui/init.st:915](std/gui/init.st#L915)

---

### `setTextColor(id: int, r: int, g: int, b: int) void`

Set text color on any widget (Text, Button, Icon). 

**Source:** [std/gui/init.st:920](std/gui/init.st#L920)

---

### `setFontWeight(id: int, weight: string) void`

Set font weight: "thin","light","regular","medium","semibold","bold","extrabold","black". 

**Source:** [std/gui/init.st:925](std/gui/init.st#L925)

---

### `setFontFamily(id: int, family: string) void`

Set font family (e.g. "sans-serif", "monospace", "serif"). 

**Source:** [std/gui/init.st:930](std/gui/init.st#L930)

---

### `setItalic(id: int, italic: bool) void`

Set italic style. 

**Source:** [std/gui/init.st:935](std/gui/init.st#L935)

---

### `setTextAlign(id: int, align: string) void`

Set text alignment on a Text widget: "left", "center", "right". 

**Source:** [std/gui/init.st:940](std/gui/init.st#L940)

---

### `StyledTextFull(text: string, fontSize: float, r: int, g: int, b: int, weight: string, family: string) int`

Create text with full typography control. 

**Source:** [std/gui/init.st:945](std/gui/init.st#L945)

---

### `ItalicText(text: string, fontSize: float) int`

Create italic text. 

**Source:** [std/gui/init.st:955](std/gui/init.st#L955)

---

### `MonoText(text: string, fontSize: float) int`

Create monospace text (code-style). 

**Source:** [std/gui/init.st:963](std/gui/init.st#L963)

---

### `registerFontFile(family: string, path: string) void`

Register a font from a local .ttf or .otf file. Variant: "regular", "bold", "italic", "bolditalic", "variable" 

Example: registerFontFile("MyFont", "/path/to/MyFont-Regular.ttf"); registerFontFile("MyFont", "/path/to/MyFont-Bold.ttf", "bold"); 

**Source:** [std/gui/init.st:980](std/gui/init.st#L980)

---

### `registerFontVariant(family: string, path: string, variant: string) void`

Register a font variant from a local file. 

**Source:** [std/gui/init.st:985](std/gui/init.st#L985)

---

### `registerFontFromURL(family: string, url: string) void`

Register a font from a URL (downloads and caches automatically). Supports Google Fonts direct download links. 

Example: registerFontFromURL("Roboto", "https://github.com/google/fonts/raw/main/ofl/roboto/Roboto%5Bwdth%2Cwght%5D.ttf"); 

**Source:** [std/gui/init.st:994](std/gui/init.st#L994)

---

### `registerFontVariantFromURL(family: string, url: string, variant: string) void`

Register a font variant from a URL. 

**Source:** [std/gui/init.st:999](std/gui/init.st#L999)

---

### `setDefaultFont(family: string) void`

Set the default font family for all text rendering. Inter is the default. Call this to change it. 

Example: setDefaultFont("Roboto"); 

**Source:** [std/gui/init.st:1008](std/gui/init.st#L1008)

---

### `setSize(id: int, width: float, height: float) void`

Set the size of a widget. 

**Source:** [std/gui/init.st:1017](std/gui/init.st#L1017)

---

### `setPadding(id: int, all: float) void`

Set padding on all sides. 

**Source:** [std/gui/init.st:1022](std/gui/init.st#L1022)

---

### `setMargin(id: int, all: float) void`

Set margin on all sides. 

**Source:** [std/gui/init.st:1027](std/gui/init.st#L1027)

---

### `setBackground(id: int, r: int, g: int, b: int) void`

Set background color (RGB). 

**Source:** [std/gui/init.st:1032](std/gui/init.st#L1032)

---

### `setBorder(id: int, width: float, r: int, g: int, b: int) void`

Set border. 

**Source:** [std/gui/init.st:1037](std/gui/init.st#L1037)

---

### `setBorderRadius(id: int, radius: float) void`

Set border radius (rounded corners). 

**Source:** [std/gui/init.st:1042](std/gui/init.st#L1042)

---

### `setShadow(id: int) void`

Add a drop shadow. 

**Source:** [std/gui/init.st:1047](std/gui/init.st#L1047)

---

### `setVisible(id: int, visible: bool) void`

Set visibility. 

**Source:** [std/gui/init.st:1052](std/gui/init.st#L1052)

---

### `setEnabled(id: int, enabled: bool) void`

Set enabled/disabled state. 

**Source:** [std/gui/init.st:1057](std/gui/init.st#L1057)

---

### `setFlex(id: int, flex: float) void`

Set flex grow factor. 

**Source:** [std/gui/init.st:1062](std/gui/init.st#L1062)

---

### `setOpacity(id: int, opacity: float) void`

Set opacity (0.0 to 1.0). 

**Source:** [std/gui/init.st:1067](std/gui/init.st#L1067)

---

### `Link(text: string, path: string, router: any) int`

Convenience: create a navigation link button. 

**Source:** [std/gui/init.st:1146](std/gui/init.st#L1146)

---

### `onMount(widgetId: int, callback: any) void`

Register a callback that runs once after a widget is added to the tree. 

**Source:** [std/gui/init.st:1213](std/gui/init.st#L1213)

---

### `onDestroy(widgetId: int, callback: any) void`

Register a callback that runs when a widget is removed from the tree. 

**Source:** [std/gui/init.st:1218](std/gui/init.st#L1218)

---

### `onUpdate(widgetId: int, callback: any) void`

Register a callback that runs when a widget is re-rendered. 

**Source:** [std/gui/init.st:1223](std/gui/init.st#L1223)

---

### `triggerMount(widgetId: int) void`

Trigger mount callbacks for a widget (call after adding to tree). 

**Source:** [std/gui/init.st:1228](std/gui/init.st#L1228)

---

### `triggerDestroy(widgetId: int) void`

Trigger destroy callbacks for a widget (call before removing from tree). 

**Source:** [std/gui/init.st:1233](std/gui/init.st#L1233)

---

### `Card(children: array<int>) int`

Create a card — elevated container with rounded corners and shadow. 

**Source:** [std/gui/init.st:1242](std/gui/init.st#L1242)

---

### `ElevatedCard(elevation: float, children: array<int>) int`

Create a card with custom elevation. 

**Source:** [std/gui/init.st:1248](std/gui/init.st#L1248)

---

### `Divider() int`

Create a horizontal divider line. 

**Source:** [std/gui/init.st:1254](std/gui/init.st#L1254)

---

### `VerticalDivider() int`

Create a vertical divider line. 

**Source:** [std/gui/init.st:1259](std/gui/init.st#L1259)

---

### `ThickDivider(thickness: float) int`

Create a divider with custom thickness. 

**Source:** [std/gui/init.st:1264](std/gui/init.st#L1264)

---

### `Badge(label: string) int`

Create a badge with a text label (e.g., notification count). 

**Source:** [std/gui/init.st:1269](std/gui/init.st#L1269)

---

### `setBadgeLabel(id: int, label: string) void`

Update the badge label. 

**Source:** [std/gui/init.st:1274](std/gui/init.st#L1274)

---

### `Tooltip(message: string, child: int) int`

Create a tooltip that shows a message on hover. 

**Source:** [std/gui/init.st:1279](std/gui/init.st#L1279)

---

### `Chip(label: string) int`

Create a chip (small tag/filter element). 

**Source:** [std/gui/init.st:1286](std/gui/init.st#L1286)

---

### `setChipSelected(id: int, selected: bool) void`

Set chip selected state. 

**Source:** [std/gui/init.st:1291](std/gui/init.st#L1291)

---

### `isChipSelected(id: int) bool`

Check if a chip is selected. 

**Source:** [std/gui/init.st:1296](std/gui/init.st#L1296)

---

### `FAB(icon: string) int`

Create a floating action button. 

**Source:** [std/gui/init.st:1301](std/gui/init.st#L1301)

---

### `ProgressBar(value: float) int`

Create a linear progress bar (0.0 to 1.0). 

**Source:** [std/gui/init.st:1306](std/gui/init.st#L1306)

---

### `setProgress(id: int, value: float) void`

Update the progress bar value. 

**Source:** [std/gui/init.st:1311](std/gui/init.st#L1311)

---

### `setProgressIndeterminate(id: int, indeterminate: bool) void`

Set a progress bar to indeterminate mode (animated). 

**Source:** [std/gui/init.st:1316](std/gui/init.st#L1316)

---

### `CircularProgress() int`

Create a circular progress indicator. 

**Source:** [std/gui/init.st:1321](std/gui/init.st#L1321)

---

### `CircularProgressValue(value: float) int`

Create a circular progress with a specific value (0.0 to 1.0). 

**Source:** [std/gui/init.st:1326](std/gui/init.st#L1326)

---

### `setCircularProgress(id: int, value: float) void`

Update circular progress value. 

**Source:** [std/gui/init.st:1331](std/gui/init.st#L1331)

---

### `SnackBar(message: string) int`

Create a snackbar (temporary message at bottom). 

**Source:** [std/gui/init.st:1336](std/gui/init.st#L1336)

---

### `showSnackBar(id: int) void`

Show a snackbar. 

**Source:** [std/gui/init.st:1341](std/gui/init.st#L1341)

---

### `hideSnackBar(id: int) void`

Hide a snackbar. 

**Source:** [std/gui/init.st:1346](std/gui/init.st#L1346)

---

### `setSnackBarMessage(id: int, message: string) void`

Update the snackbar message. 

**Source:** [std/gui/init.st:1351](std/gui/init.st#L1351)

---

### `Wrap(spacing: float, children: array<int>) int`

Create a wrap layout (flow, wraps to next line). 

**Source:** [std/gui/init.st:1356](std/gui/init.st#L1356)

---

### `WrapCustom(spacing: float, runSpacing: float, children: array<int>) int`

Create a wrap layout with custom run spacing. 

**Source:** [std/gui/init.st:1362](std/gui/init.st#L1362)

---

### `ExpansionPanel(title: string, children: array<int>) int`

Create an expansion panel (collapsible section). 

**Source:** [std/gui/init.st:1368](std/gui/init.st#L1368)

---

### `setExpanded(id: int, expanded: bool) void`

Set expansion panel expanded state. 

**Source:** [std/gui/init.st:1374](std/gui/init.st#L1374)

---

### `isExpanded(id: int) bool`

Check if an expansion panel is expanded. 

**Source:** [std/gui/init.st:1379](std/gui/init.st#L1379)

---

### `Scaffold(appBarId: int, bodyId: int) int`

Create a scaffold layout (appbar + body + optional FAB). 

**Source:** [std/gui/init.st:1384](std/gui/init.st#L1384)

---

### `ScaffoldWithFAB(appBarId: int, bodyId: int, fabId: int) int`

Create a scaffold with a floating action button. 

**Source:** [std/gui/init.st:1392](std/gui/init.st#L1392)

---

### `BottomNavBar() int`

Create a bottom navigation bar. 

**Source:** [std/gui/init.st:1401](std/gui/init.st#L1401)

---

### `addNavItem(id: int, icon: string, label: string) void`

Add an item to a bottom nav bar. 

**Source:** [std/gui/init.st:1406](std/gui/init.st#L1406)

---

### `getActiveNavItem(id: int) int`

Get the active nav item index. 

**Source:** [std/gui/init.st:1411](std/gui/init.st#L1411)

---

### `setActiveNavItem(id: int, index: int) void`

Set the active nav item index. 

**Source:** [std/gui/init.st:1416](std/gui/init.st#L1416)

---

### `FormField(label: string, inputId: int) int`

Create a form field with label wrapping an input widget. 

**Source:** [std/gui/init.st:1425](std/gui/init.st#L1425)

---

### `addRequired(fieldId: int, errorMsg: string) void`

Add a required validation rule to a form field. 

**Source:** [std/gui/init.st:1430](std/gui/init.st#L1430)

---

### `addMinLength(fieldId: int, minLen: int, errorMsg: string) void`

Add a minimum length validation rule. 

**Source:** [std/gui/init.st:1435](std/gui/init.st#L1435)

---

### `addMaxLength(fieldId: int, maxLen: int, errorMsg: string) void`

Add a maximum length validation rule. 

**Source:** [std/gui/init.st:1440](std/gui/init.st#L1440)

---

### `addEmailValidation(fieldId: int, errorMsg: string) void`

Add an email validation rule. 

**Source:** [std/gui/init.st:1445](std/gui/init.st#L1445)

---

### `getFieldError(fieldId: int) string`

Get the current error message of a form field. 

**Source:** [std/gui/init.st:1450](std/gui/init.st#L1450)

---

### `Form(fields: array<int>) int`

Create a form from an array of field widget IDs. 

**Source:** [std/gui/init.st:1455](std/gui/init.st#L1455)

---

### `FormWithNames(names: array<string>, fieldIds: array<int>) int`

Create a form with named fields. 

**Source:** [std/gui/init.st:1464](std/gui/init.st#L1464)

---

### `validateForm(formId: int) bool`

Validate all fields in a form. 

**Source:** [std/gui/init.st:1475](std/gui/init.st#L1475)

---

### `resetForm(formId: int) void`

Reset all field errors in a form. 

**Source:** [std/gui/init.st:1480](std/gui/init.st#L1480)

---

### `submitForm(formId: int) void`

Submit a form (validates first, then calls onSubmit if valid). 

**Source:** [std/gui/init.st:1485](std/gui/init.st#L1485)

---

### `onFormSubmit(formId: int, callback: any) void`

Set the submit callback for a form. 

**Source:** [std/gui/init.st:1490](std/gui/init.st#L1490)

---

### `GestureDetector(child: int) int`

Create a gesture detector that wraps a child widget. Detects double-tap, long-press, drag, and swipe gestures. 

**Source:** [std/gui/init.st:1500](std/gui/init.st#L1500)

---

### `onDoubleTap(id: int, callback: any) void`

Set a double-tap handler on a gesture detector. 

**Source:** [std/gui/init.st:1507](std/gui/init.st#L1507)

---

### `onLongPress(id: int, callback: any) void`

Set a long-press handler on a gesture detector. 

**Source:** [std/gui/init.st:1512](std/gui/init.st#L1512)

---

### `onDragStart(id: int, callback: any) void`

Set a drag start handler. Callback: fn(x: float, y: float) void 

**Source:** [std/gui/init.st:1517](std/gui/init.st#L1517)

---

### `onDrag(id: int, callback: any) void`

Set a drag handler. Callback: fn(x: float, y: float, dx: float, dy: float) void 

**Source:** [std/gui/init.st:1522](std/gui/init.st#L1522)

---

### `onDragEnd(id: int, callback: any) void`

Set a drag end handler. Callback: fn() void 

**Source:** [std/gui/init.st:1527](std/gui/init.st#L1527)

---

### `onSwipe(id: int, callback: any) void`

Set a swipe handler. Callback: fn(direction: string) void Direction is one of: "left", "right", "up", "down" 

**Source:** [std/gui/init.st:1533](std/gui/init.st#L1533)

---

### `ErrorBoundary(children: array<int>) int`

Create an error boundary that catches child rendering errors. Shows a fallback widget when an error occurs. 

**Source:** [std/gui/init.st:1543](std/gui/init.st#L1543)

---

### `ErrorBoundaryWithFallback(fallbackId: int, children: array<int>) int`

Create an error boundary with a fallback widget. 

**Source:** [std/gui/init.st:1552](std/gui/init.st#L1552)

---

### `onError(id: int, callback: any) void`

Set the error callback for an error boundary. Callback: fn(message: string) void 

**Source:** [std/gui/init.st:1563](std/gui/init.st#L1563)

---

### `triggerError(id: int, message: string) void`

Manually trigger an error on an error boundary. 

**Source:** [std/gui/init.st:1568](std/gui/init.st#L1568)

---

### `resetError(id: int) void`

Reset an error boundary to its normal state. 

**Source:** [std/gui/init.st:1573](std/gui/init.st#L1573)

---

### `hasError(id: int) bool`

Check if an error boundary currently has an error. 

**Source:** [std/gui/init.st:1578](std/gui/init.st#L1578)

---

### `getWindowWidth() float`

Get the current window width. 

**Source:** [std/gui/init.st:1587](std/gui/init.st#L1587)

---

### `getWindowHeight() float`

Get the current window height. 

**Source:** [std/gui/init.st:1592](std/gui/init.st#L1592)

---

### `getOrientation() string`

Get the current orientation: "portrait" or "landscape". 

**Source:** [std/gui/init.st:1597](std/gui/init.st#L1597)

---

### `getBreakpoint() string`

Get the current breakpoint: "mobile", "tablet", or "desktop". 

**Source:** [std/gui/init.st:1602](std/gui/init.st#L1602)

---

### `Responsive(mobileBuilder: any, tabletBuilder: any, desktopBuilder: any) int`

Create a responsive widget that shows different content based on screen size. Pass builder functions for each breakpoint. 

**Source:** [std/gui/init.st:1608](std/gui/init.st#L1608)

---

### `ResponsiveMD(mobileBuilder: any, desktopBuilder: any) int`

Create a responsive widget with only mobile and desktop builders. Tablet falls back to desktop. 

**Source:** [std/gui/init.st:1618](std/gui/init.st#L1618)

---

### `FutureBuilder(loadingId: int, successId: int, errorId: int) int`

Create a FutureBuilder that shows different widgets based on async state. Pass widget IDs for loading, success, and error states. 

**Source:** [std/gui/init.st:1631](std/gui/init.st#L1631)

---

### `setAsyncState(id: int, state: string) void`

Set the async state of a FutureBuilder: "loading", "success", or "error". 

**Source:** [std/gui/init.st:1640](std/gui/init.st#L1640)

---

### `getAsyncState(id: int) string`

Get the current async state of a FutureBuilder. 

**Source:** [std/gui/init.st:1645](std/gui/init.st#L1645)

---

### `Suspense(fallbackId: int, children: array<int>) int`

Create a Suspense widget that shows a fallback until content is ready. 

**Source:** [std/gui/init.st:1650](std/gui/init.st#L1650)

---

### `setSuspenseReady(id: int, ready: bool) void`

Set whether a Suspense widget's content is ready to show. 

**Source:** [std/gui/init.st:1660](std/gui/init.st#L1660)

---

### `AnimatedContainer(duration: float, children: array<int>) int`

Create an animated container that smoothly transitions size and color. 

**Source:** [std/gui/init.st:1669](std/gui/init.st#L1669)

---

### `animateWidth(id: int, width: float) void`

Animate the container width to a target value. 

**Source:** [std/gui/init.st:1675](std/gui/init.st#L1675)

---

### `animateHeight(id: int, height: float) void`

Animate the container height to a target value. 

**Source:** [std/gui/init.st:1680](std/gui/init.st#L1680)

---

### `FadeTransition(duration: float, children: array<int>) int`

Create a fade transition wrapper. 

**Source:** [std/gui/init.st:1685](std/gui/init.st#L1685)

---

### `fadeIn(id: int) void`

Fade the widget in (opacity 0 -> 1). 

**Source:** [std/gui/init.st:1691](std/gui/init.st#L1691)

---

### `fadeOut(id: int) void`

Fade the widget out (opacity 1 -> 0). 

**Source:** [std/gui/init.st:1696](std/gui/init.st#L1696)

---

### `SlideTransition(direction: string, duration: float, children: array<int>) int`

Create a slide transition wrapper. Direction: "left", "right", "up", "down" 

**Source:** [std/gui/init.st:1702](std/gui/init.st#L1702)

---

### `slideIn(id: int) void`

Slide the widget in from off-screen. 

**Source:** [std/gui/init.st:1708](std/gui/init.st#L1708)

---

### `slideOut(id: int) void`

Slide the widget out off-screen. 

**Source:** [std/gui/init.st:1713](std/gui/init.st#L1713)

---

### `ScaleTransition(duration: float, children: array<int>) int`

Create a scale transition wrapper. 

**Source:** [std/gui/init.st:1718](std/gui/init.st#L1718)

---

### `scaleIn(id: int) void`

Scale the widget in (0 -> 1). 

**Source:** [std/gui/init.st:1724](std/gui/init.st#L1724)

---

### `scaleOut(id: int) void`

Scale the widget out (1 -> 0). 

**Source:** [std/gui/init.st:1729](std/gui/init.st#L1729)

---

### `destroy(id: int) void`

Destroy a single widget. 

**Source:** [std/gui/init.st:1738](std/gui/init.st#L1738)

---

### `destroyAll() void`

Destroy all widgets and the app. 

**Source:** [std/gui/init.st:1743](std/gui/init.st#L1743)

---

## Classes

### Class: `App`

Application window and event loop. 

Example: val app = gui.App("My App", 800, 600); app.root(gui.Text("Hello!")); app.run(); 

**Properties:**

- `title: string`
- `width: int`
- `height: int`
- `rootWidget: int`

**Methods:**

#### `constructor(title: string, width: int, height: int) void`

#### `root(widget: int) void`

Set the root widget of the application.

#### `run() void`

Start the event loop (blocks until window is closed).

#### `quit() void`

Stop the event loop.

#### `setTheme(theme: string) void`

Set the color theme ("light" or "dark").

#### `setFPS(fps: int) void`

Set target frames per second.

**Source:** [std/gui/init.st:317](std/gui/init.st#L317)

---

### Class: `State`

Reactive state container. 

Example: val count = State(0); println(count.get()); count.set(count.get() + 1); 

**Properties:**

- `id: int`

**Methods:**

#### `constructor(initial: any) void`

#### `get() any`

#### `set(value: any) void`

**Source:** [std/gui/init.st:368](std/gui/init.st#L368)

---

### Class: `DerivedState`

Derived state that computes a value from other state. Wraps Computed (Signal-based) for automatic dependency tracking. 

**Properties:**

- `id: int`

**Methods:**

#### `constructor(compute: any) void`

#### `get() any`

**Source:** [std/gui/init.st:386](std/gui/init.st#L386)

---

### Class: `Signal`

Reactive signal with auto-tracking. When read inside a createEffect() callback, the effect automatically re-runs when this signal changes. 

Example: val count = Signal(0); createEffect(fn() void { println("Count changed: ${count.get()}"); }); count.set(1);  // effect re-runs automatically 

**Properties:**

- `id: int`

**Methods:**

#### `constructor(initial: any) void`

#### `get() any`

Get the value. If called inside an effect, subscribes the effect.

#### `set(value: any) void`

Set the value. Notifies all subscribed effects.

#### `peek() any`

Read without tracking (won't subscribe the current effect).

**Source:** [std/gui/init.st:412](std/gui/init.st#L412)

---

### Class: `Computed`

Computed (memoized) signal that derives from other signals. Automatically recomputes when any dependency changes. 

Example: val count = Signal(5); val doubled = Computed(fn() any => count.get() as int * 2); println(doubled.get());  // 10 count.set(10); println(doubled.get());  // 20 

**Properties:**

- `id: int`

**Methods:**

#### `constructor(compute: any) void`

#### `get() any`

Get the cached value. Recomputes if dependencies changed.

**Source:** [std/gui/init.st:444](std/gui/init.st#L444)

---

### Class: `Router`

Router for single-page app navigation. val router = Router(); router.route("/", fn() int => HomePage()); router.route("/user/:id", fn() int => UserPage(router.param("id"))); router.notFound(fn() int => NotFoundPage()); router.navigate("/"); 

**Properties:**

- `id: int`

**Methods:**

#### `constructor() void`

#### `route(path: string, builder: any) void`

Register a route with a path pattern and builder function. Patterns: "/" (exact), "/user/:id" (param), "/files/*" (wildcard)

#### `guard(path: string, guardFn: any) void`

Add a guard function to a route. Guard returns bool.

#### `notFound(builder: any) void`

Set the 404 handler.

#### `navigate(path: string) void`

Navigate to a path. Matches route and executes builder.

#### `back() void`

Go back in history.

#### `forward() void`

Go forward in history.

#### `replace(path: string) void`

Replace current route without adding to history.

#### `param(name: string) string`

Get a route parameter value (e.g., ":id" → param("id")).

#### `query(name: string) string`

Get a query parameter value (e.g., "?q=hello" → query("q")).

#### `currentPath() string`

Get the current route path.

#### `widget() int`

Get the widget ID of the current route.

**Source:** [std/gui/init.st:1081](std/gui/init.st#L1081)

---

### Class: `Store`

**Properties:**

- `id: int`

**Methods:**

#### `constructor() void`

#### `get(key: string) any`

Read a field from the store.

#### `set(key: string, value: any) void`

Write a field to the store, notifying subscribers.

#### `subscribe(key: string, callback: any) int`

Subscribe to changes on a specific key. Returns subscription ID.

#### `unsubscribe(subscriptionId: int) void`

Remove a subscription by ID.

**Source:** [std/gui/init.st:1158](std/gui/init.st#L1158)

---

### Class: `Context`

**Properties:**

- `id: int`

**Methods:**

#### `constructor(name: string, defaultValue: any) void`

#### `provide(value: any) void`

Provide a value into this context.

#### `consume() any`

Consume the current value from this context.

**Source:** [std/gui/init.st:1190](std/gui/init.st#L1190)

---
