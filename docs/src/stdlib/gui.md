---
title: gui
---

# Package: gui

## Functions

### `__gui_app_create(title: string, width: int, height: int) bool`

*Native function*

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

### `__gui_effect_create(closure: any) int`

*Native function*

**Source:** [std/gui/init.st:148](std/gui/init.st#L148)

---

### `__gui_effect_dispose(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:149](std/gui/init.st#L149)

---

### `__gui_computed_create(closure: any) int`

*Native function*

**Source:** [std/gui/init.st:150](std/gui/init.st#L150)

---

### `__gui_computed_get(id: int) any`

*Native function*

**Source:** [std/gui/init.st:151](std/gui/init.st#L151)

---

### `__gui_batch(closure: any) bool`

*Native function*

**Source:** [std/gui/init.st:152](std/gui/init.st#L152)

---

### `__gui_untrack(closure: any) any`

*Native function*

**Source:** [std/gui/init.st:153](std/gui/init.st#L153)

---

### `__gui_on_cleanup(closure: any) bool`

*Native function*

**Source:** [std/gui/init.st:154](std/gui/init.st#L154)

---

### `__gui_router_create() int`

*Native function*

**Source:** [std/gui/init.st:157](std/gui/init.st#L157)

---

### `__gui_router_add_route(routerId: int, path: string, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:158](std/gui/init.st#L158)

---

### `__gui_router_add_guard(routerId: int, path: string, guardFn: any) bool`

*Native function*

**Source:** [std/gui/init.st:159](std/gui/init.st#L159)

---

### `__gui_router_set_not_found(routerId: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:160](std/gui/init.st#L160)

---

### `__gui_router_navigate(routerId: int, path: string) bool`

*Native function*

**Source:** [std/gui/init.st:161](std/gui/init.st#L161)

---

### `__gui_router_back(routerId: int) bool`

*Native function*

**Source:** [std/gui/init.st:162](std/gui/init.st#L162)

---

### `__gui_router_forward(routerId: int) bool`

*Native function*

**Source:** [std/gui/init.st:163](std/gui/init.st#L163)

---

### `__gui_router_replace(routerId: int, path: string) bool`

*Native function*

**Source:** [std/gui/init.st:164](std/gui/init.st#L164)

---

### `__gui_router_get_param(routerId: int, name: string) string`

*Native function*

**Source:** [std/gui/init.st:165](std/gui/init.st#L165)

---

### `__gui_router_get_query(routerId: int, name: string) string`

*Native function*

**Source:** [std/gui/init.st:166](std/gui/init.st#L166)

---

### `__gui_router_get_path(routerId: int) string`

*Native function*

**Source:** [std/gui/init.st:167](std/gui/init.st#L167)

---

### `__gui_router_get_widget(routerId: int) int`

*Native function*

**Source:** [std/gui/init.st:168](std/gui/init.st#L168)

---

### `__gui_store_create() int`

*Native function*

**Source:** [std/gui/init.st:171](std/gui/init.st#L171)

---

### `__gui_store_get(id: int, key: string) any`

*Native function*

**Source:** [std/gui/init.st:172](std/gui/init.st#L172)

---

### `__gui_store_set(id: int, key: string, value: any) bool`

*Native function*

**Source:** [std/gui/init.st:173](std/gui/init.st#L173)

---

### `__gui_store_subscribe(id: int, key: string, callback: any) int`

*Native function*

**Source:** [std/gui/init.st:174](std/gui/init.st#L174)

---

### `__gui_store_unsubscribe(subscriptionId: int) bool`

*Native function*

**Source:** [std/gui/init.st:175](std/gui/init.st#L175)

---

### `__gui_context_create(name: string, defaultValue: any) int`

*Native function*

**Source:** [std/gui/init.st:178](std/gui/init.st#L178)

---

### `__gui_context_provide(contextId: int, value: any) bool`

*Native function*

**Source:** [std/gui/init.st:179](std/gui/init.st#L179)

---

### `__gui_context_consume(contextId: int) any`

*Native function*

**Source:** [std/gui/init.st:180](std/gui/init.st#L180)

---

### `__gui_lifecycle_on_mount(widgetId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:183](std/gui/init.st#L183)

---

### `__gui_lifecycle_on_destroy(widgetId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:184](std/gui/init.st#L184)

---

### `__gui_lifecycle_on_update(widgetId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:185](std/gui/init.st#L185)

---

### `__gui_lifecycle_trigger_mount(widgetId: int) bool`

*Native function*

**Source:** [std/gui/init.st:186](std/gui/init.st#L186)

---

### `__gui_lifecycle_trigger_destroy(widgetId: int) bool`

*Native function*

**Source:** [std/gui/init.st:187](std/gui/init.st#L187)

---

### `__gui_card_create(elevation: float) int`

*Native function*

**Source:** [std/gui/init.st:190](std/gui/init.st#L190)

---

### `__gui_divider_create(vertical: bool, thickness: float) int`

*Native function*

**Source:** [std/gui/init.st:191](std/gui/init.st#L191)

---

### `__gui_badge_create(label: string) int`

*Native function*

**Source:** [std/gui/init.st:192](std/gui/init.st#L192)

---

### `__gui_badge_set_label(id: int, label: string) bool`

*Native function*

**Source:** [std/gui/init.st:193](std/gui/init.st#L193)

---

### `__gui_tooltip_create(message: string) int`

*Native function*

**Source:** [std/gui/init.st:194](std/gui/init.st#L194)

---

### `__gui_chip_create(label: string) int`

*Native function*

**Source:** [std/gui/init.st:195](std/gui/init.st#L195)

---

### `__gui_chip_set_selected(id: int, selected: bool) bool`

*Native function*

**Source:** [std/gui/init.st:196](std/gui/init.st#L196)

---

### `__gui_chip_is_selected(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:197](std/gui/init.st#L197)

---

### `__gui_fab_create(icon: string) int`

*Native function*

**Source:** [std/gui/init.st:198](std/gui/init.st#L198)

---

### `__gui_progressbar_create(value: float) int`

*Native function*

**Source:** [std/gui/init.st:199](std/gui/init.st#L199)

---

### `__gui_progressbar_set_value(id: int, value: float) bool`

*Native function*

**Source:** [std/gui/init.st:200](std/gui/init.st#L200)

---

### `__gui_progressbar_set_indeterminate(id: int, indeterminate: bool) bool`

*Native function*

**Source:** [std/gui/init.st:201](std/gui/init.st#L201)

---

### `__gui_circular_progress_create(value: float) int`

*Native function*

**Source:** [std/gui/init.st:202](std/gui/init.st#L202)

---

### `__gui_circular_progress_set_value(id: int, value: float) bool`

*Native function*

**Source:** [std/gui/init.st:203](std/gui/init.st#L203)

---

### `__gui_snackbar_create(message: string) int`

*Native function*

**Source:** [std/gui/init.st:204](std/gui/init.st#L204)

---

### `__gui_snackbar_show(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:205](std/gui/init.st#L205)

---

### `__gui_snackbar_hide(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:206](std/gui/init.st#L206)

---

### `__gui_snackbar_set_message(id: int, message: string) bool`

*Native function*

**Source:** [std/gui/init.st:207](std/gui/init.st#L207)

---

### `__gui_wrap_create(spacing: float, runSpacing: float) int`

*Native function*

**Source:** [std/gui/init.st:208](std/gui/init.st#L208)

---

### `__gui_expansion_panel_create(title: string) int`

*Native function*

**Source:** [std/gui/init.st:209](std/gui/init.st#L209)

---

### `__gui_expansion_panel_set_expanded(id: int, expanded: bool) bool`

*Native function*

**Source:** [std/gui/init.st:210](std/gui/init.st#L210)

---

### `__gui_expansion_panel_is_expanded(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:211](std/gui/init.st#L211)

---

### `__gui_scaffold_create() int`

*Native function*

**Source:** [std/gui/init.st:212](std/gui/init.st#L212)

---

### `__gui_scaffold_set_appbar(scaffoldId: int, appbarId: int) bool`

*Native function*

**Source:** [std/gui/init.st:213](std/gui/init.st#L213)

---

### `__gui_scaffold_set_body(scaffoldId: int, bodyId: int) bool`

*Native function*

**Source:** [std/gui/init.st:214](std/gui/init.st#L214)

---

### `__gui_scaffold_set_fab(scaffoldId: int, fabId: int) bool`

*Native function*

**Source:** [std/gui/init.st:215](std/gui/init.st#L215)

---

### `__gui_bottomnav_create() int`

*Native function*

**Source:** [std/gui/init.st:216](std/gui/init.st#L216)

---

### `__gui_bottomnav_add_item(id: int, icon: string, label: string) bool`

*Native function*

**Source:** [std/gui/init.st:217](std/gui/init.st#L217)

---

### `__gui_bottomnav_get_active(id: int) int`

*Native function*

**Source:** [std/gui/init.st:218](std/gui/init.st#L218)

---

### `__gui_bottomnav_set_active(id: int, index: int) bool`

*Native function*

**Source:** [std/gui/init.st:219](std/gui/init.st#L219)

---

### `__gui_form_create() int`

*Native function*

**Source:** [std/gui/init.st:222](std/gui/init.st#L222)

---

### `__gui_form_add_field(formId: int, name: string, fieldId: int) bool`

*Native function*

**Source:** [std/gui/init.st:223](std/gui/init.st#L223)

---

### `__gui_form_validate(formId: int) bool`

*Native function*

**Source:** [std/gui/init.st:224](std/gui/init.st#L224)

---

### `__gui_form_reset(formId: int) bool`

*Native function*

**Source:** [std/gui/init.st:225](std/gui/init.st#L225)

---

### `__gui_form_submit(formId: int) bool`

*Native function*

**Source:** [std/gui/init.st:226](std/gui/init.st#L226)

---

### `__gui_form_set_onsubmit(formId: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:227](std/gui/init.st#L227)

---

### `__gui_formfield_create(label: string, inputId: int) int`

*Native function*

**Source:** [std/gui/init.st:228](std/gui/init.st#L228)

---

### `__gui_formfield_add_required(fieldId: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:229](std/gui/init.st#L229)

---

### `__gui_formfield_add_min_length(fieldId: int, minLen: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:230](std/gui/init.st#L230)

---

### `__gui_formfield_add_max_length(fieldId: int, maxLen: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:231](std/gui/init.st#L231)

---

### `__gui_formfield_add_email(fieldId: int, errorMsg: string) bool`

*Native function*

**Source:** [std/gui/init.st:232](std/gui/init.st#L232)

---

### `__gui_formfield_get_error(fieldId: int) string`

*Native function*

**Source:** [std/gui/init.st:233](std/gui/init.st#L233)

---

### `__gui_gesture_detector_create() int`

*Native function*

**Source:** [std/gui/init.st:236](std/gui/init.st#L236)

---

### `__gui_gesture_set_on_double_tap(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:237](std/gui/init.st#L237)

---

### `__gui_gesture_set_on_long_press(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:238](std/gui/init.st#L238)

---

### `__gui_gesture_set_on_drag_start(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:239](std/gui/init.st#L239)

---

### `__gui_gesture_set_on_drag(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:240](std/gui/init.st#L240)

---

### `__gui_gesture_set_on_drag_end(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:241](std/gui/init.st#L241)

---

### `__gui_gesture_set_on_swipe(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:242](std/gui/init.st#L242)

---

### `__gui_error_boundary_create() int`

*Native function*

**Source:** [std/gui/init.st:245](std/gui/init.st#L245)

---

### `__gui_error_boundary_set_fallback(id: int, fallbackId: int) bool`

*Native function*

**Source:** [std/gui/init.st:246](std/gui/init.st#L246)

---

### `__gui_error_boundary_set_on_error(id: int, callback: any) bool`

*Native function*

**Source:** [std/gui/init.st:247](std/gui/init.st#L247)

---

### `__gui_error_boundary_set_error(id: int, message: string) bool`

*Native function*

**Source:** [std/gui/init.st:248](std/gui/init.st#L248)

---

### `__gui_error_boundary_reset(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:249](std/gui/init.st#L249)

---

### `__gui_error_boundary_has_error(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:250](std/gui/init.st#L250)

---

### `__gui_media_query_width() float`

*Native function*

**Source:** [std/gui/init.st:253](std/gui/init.st#L253)

---

### `__gui_media_query_height() float`

*Native function*

**Source:** [std/gui/init.st:254](std/gui/init.st#L254)

---

### `__gui_media_query_orientation() string`

*Native function*

**Source:** [std/gui/init.st:255](std/gui/init.st#L255)

---

### `__gui_media_query_breakpoint() string`

*Native function*

**Source:** [std/gui/init.st:256](std/gui/init.st#L256)

---

### `__gui_responsive_create() int`

*Native function*

**Source:** [std/gui/init.st:257](std/gui/init.st#L257)

---

### `__gui_responsive_set_mobile(id: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:258](std/gui/init.st#L258)

---

### `__gui_responsive_set_tablet(id: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:259](std/gui/init.st#L259)

---

### `__gui_responsive_set_desktop(id: int, builder: any) bool`

*Native function*

**Source:** [std/gui/init.st:260](std/gui/init.st#L260)

---

### `__gui_future_builder_create() int`

*Native function*

**Source:** [std/gui/init.st:263](std/gui/init.st#L263)

---

### `__gui_future_builder_set_loading(id: int, loadingId: int) bool`

*Native function*

**Source:** [std/gui/init.st:264](std/gui/init.st#L264)

---

### `__gui_future_builder_set_success(id: int, successId: int) bool`

*Native function*

**Source:** [std/gui/init.st:265](std/gui/init.st#L265)

---

### `__gui_future_builder_set_error(id: int, errorId: int) bool`

*Native function*

**Source:** [std/gui/init.st:266](std/gui/init.st#L266)

---

### `__gui_future_builder_set_state(id: int, state: string) bool`

*Native function*

**Source:** [std/gui/init.st:267](std/gui/init.st#L267)

---

### `__gui_future_builder_get_state(id: int) string`

*Native function*

**Source:** [std/gui/init.st:268](std/gui/init.st#L268)

---

### `__gui_suspense_create() int`

*Native function*

**Source:** [std/gui/init.st:269](std/gui/init.st#L269)

---

### `__gui_suspense_set_fallback(id: int, fallbackId: int) bool`

*Native function*

**Source:** [std/gui/init.st:270](std/gui/init.st#L270)

---

### `__gui_suspense_set_ready(id: int, ready: bool) bool`

*Native function*

**Source:** [std/gui/init.st:271](std/gui/init.st#L271)

---

### `__gui_animated_container_create(duration: float) int`

*Native function*

**Source:** [std/gui/init.st:274](std/gui/init.st#L274)

---

### `__gui_animated_container_set_target_width(id: int, width: float) bool`

*Native function*

**Source:** [std/gui/init.st:275](std/gui/init.st#L275)

---

### `__gui_animated_container_set_target_height(id: int, height: float) bool`

*Native function*

**Source:** [std/gui/init.st:276](std/gui/init.st#L276)

---

### `__gui_fade_transition_create(duration: float) int`

*Native function*

**Source:** [std/gui/init.st:277](std/gui/init.st#L277)

---

### `__gui_fade_transition_fade_in(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:278](std/gui/init.st#L278)

---

### `__gui_fade_transition_fade_out(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:279](std/gui/init.st#L279)

---

### `__gui_slide_transition_create(direction: string, duration: float) int`

*Native function*

**Source:** [std/gui/init.st:280](std/gui/init.st#L280)

---

### `__gui_slide_transition_slide_in(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:281](std/gui/init.st#L281)

---

### `__gui_slide_transition_slide_out(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:282](std/gui/init.st#L282)

---

### `__gui_scale_transition_create(duration: float) int`

*Native function*

**Source:** [std/gui/init.st:283](std/gui/init.st#L283)

---

### `__gui_scale_transition_scale_in(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:284](std/gui/init.st#L284)

---

### `__gui_scale_transition_scale_out(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:285](std/gui/init.st#L285)

---

### `__gui_destroy_widget(id: int) bool`

*Native function*

**Source:** [std/gui/init.st:287](std/gui/init.st#L287)

---

### `__gui_destroy_all() bool`

*Native function*

**Source:** [std/gui/init.st:288](std/gui/init.st#L288)

---

### `__gui_font_register_file(family: string, path: string, variant: string) bool`

*Native function*

**Source:** [std/gui/init.st:291](std/gui/init.st#L291)

---

### `__gui_font_register_url(family: string, url: string, variant: string) bool`

*Native function*

**Source:** [std/gui/init.st:292](std/gui/init.st#L292)

---

### `__gui_font_set_default(family: string) bool`

*Native function*

**Source:** [std/gui/init.st:293](std/gui/init.st#L293)

---

### `createEffect(closure: any) int`

**Source:** [std/gui/init.st:454](std/gui/init.st#L454)

---

### `disposeEffect(id: int) void`

**Source:** [std/gui/init.st:459](std/gui/init.st#L459)

---

### `batch(closure: any) void`

**Source:** [std/gui/init.st:472](std/gui/init.st#L472)

---

### `untrack(closure: any) any`

**Source:** [std/gui/init.st:483](std/gui/init.st#L483)

---

### `onCleanup(closure: any) void`

**Source:** [std/gui/init.st:495](std/gui/init.st#L495)

---

### `addChildren(parentId: int, children: array<int>) int`

**Source:** [std/gui/init.st:503](std/gui/init.st#L503)

---

### `Text(text: string) int`

**Source:** [std/gui/init.st:515](std/gui/init.st#L515)

---

### `StyledText(text: string, fontSize: float, r: int, g: int, b: int) int`

**Source:** [std/gui/init.st:520](std/gui/init.st#L520)

---

### `BoldText(text: string, fontSize: float) int`

**Source:** [std/gui/init.st:528](std/gui/init.st#L528)

---

### `Button(label: string) int`

**Source:** [std/gui/init.st:540](std/gui/init.st#L540)

---

### `ColoredButton(label: string, r: int, g: int, b: int) int`

**Source:** [std/gui/init.st:545](std/gui/init.st#L545)

---

### `Box(children: array<int>) int`

**Source:** [std/gui/init.st:556](std/gui/init.st#L556)

---

### `Container(r: int, g: int, b: int, borderRadius: float, children: array<int>) int`

**Source:** [std/gui/init.st:562](std/gui/init.st#L562)

---

### `Image(path: string) int`

**Source:** [std/gui/init.st:574](std/gui/init.st#L574)

---

### `SizedImage(path: string, width: float, height: float) int`

**Source:** [std/gui/init.st:579](std/gui/init.st#L579)

---

### `TextField(placeholder: string) int`

**Source:** [std/gui/init.st:590](std/gui/init.st#L590)

---

### `getTextFieldValue(id: int) string`

**Source:** [std/gui/init.st:595](std/gui/init.st#L595)

---

### `setTextFieldValue(id: int, value: string) void`

**Source:** [std/gui/init.st:600](std/gui/init.st#L600)

---

### `TextArea(placeholder: string) int`

**Source:** [std/gui/init.st:605](std/gui/init.st#L605)

---

### `getTextAreaValue(id: int) string`

**Source:** [std/gui/init.st:610](std/gui/init.st#L610)

---

### `setTextAreaValue(id: int, value: string) void`

**Source:** [std/gui/init.st:615](std/gui/init.st#L615)

---

### `Checkbox(label: string) int`

**Source:** [std/gui/init.st:620](std/gui/init.st#L620)

---

### `isChecked(id: int) bool`

**Source:** [std/gui/init.st:625](std/gui/init.st#L625)

---

### `RadioButton(label: string, group: string) int`

**Source:** [std/gui/init.st:631](std/gui/init.st#L631)

---

### `isRadioSelected(id: int) bool`

**Source:** [std/gui/init.st:636](std/gui/init.st#L636)

---

### `Dropdown(placeholder: string) int`

**Source:** [std/gui/init.st:641](std/gui/init.st#L641)

---

### `addDropdownItem(id: int, item: string) void`

**Source:** [std/gui/init.st:646](std/gui/init.st#L646)

---

### `getDropdownSelected(id: int) string`

**Source:** [std/gui/init.st:651](std/gui/init.st#L651)

---

### `getDropdownSelectedIndex(id: int) int`

**Source:** [std/gui/init.st:656](std/gui/init.st#L656)

---

### `setDropdownSelected(id: int, index: int) void`

**Source:** [std/gui/init.st:661](std/gui/init.st#L661)

---

### `Icon(icon: string, size: float) int`

**Source:** [std/gui/init.st:666](std/gui/init.st#L666)

---

### `Slider(min: float, max: float) int`

**Source:** [std/gui/init.st:671](std/gui/init.st#L671)

---

### `getSliderValue(id: int) float`

**Source:** [std/gui/init.st:676](std/gui/init.st#L676)

---

### `Switch() int`

**Source:** [std/gui/init.st:681](std/gui/init.st#L681)

---

### `isSwitchOn(id: int) bool`

**Source:** [std/gui/init.st:686](std/gui/init.st#L686)

---

### `Row(spacing: float, children: array<int>) int`

**Source:** [std/gui/init.st:695](std/gui/init.st#L695)

---

### `AlignedRow(spacing: float, mainAlign: string, crossAlign: string, children: array<int>) int`

**Source:** [std/gui/init.st:701](std/gui/init.st#L701)

---

### `Column(spacing: float, children: array<int>) int`

**Source:** [std/gui/init.st:708](std/gui/init.st#L708)

---

### `AlignedColumn(spacing: float, mainAlign: string, crossAlign: string, children: array<int>) int`

**Source:** [std/gui/init.st:714](std/gui/init.st#L714)

---

### `Stack(children: array<int>) int`

**Source:** [std/gui/init.st:721](std/gui/init.st#L721)

---

### `Center(children: array<int>) int`

**Source:** [std/gui/init.st:727](std/gui/init.st#L727)

---

### `Padding(all: float, children: array<int>) int`

**Source:** [std/gui/init.st:733](std/gui/init.st#L733)

---

### `Spacer() int`

**Source:** [std/gui/init.st:739](std/gui/init.st#L739)

---

### `FixedSpacer(size: float) int`

**Source:** [std/gui/init.st:744](std/gui/init.st#L744)

---

### `ScrollView(children: array<int>) int`

**Source:** [std/gui/init.st:749](std/gui/init.st#L749)

---

### `Grid(columns: int, spacing: float, children: array<int>) int`

**Source:** [std/gui/init.st:755](std/gui/init.st#L755)

---

### `AppBar(title: string) int`

**Source:** [std/gui/init.st:765](std/gui/init.st#L765)

---

### `Dialog(title: string, children: array<int>) int`

**Source:** [std/gui/init.st:770](std/gui/init.st#L770)

---

### `openDialog(id: int, open: bool) void`

**Source:** [std/gui/init.st:776](std/gui/init.st#L776)

---

### `Drawer(width: float, children: array<int>) int`

**Source:** [std/gui/init.st:781](std/gui/init.st#L781)

---

### `openDrawer(id: int, open: bool) void`

**Source:** [std/gui/init.st:787](std/gui/init.st#L787)

---

### `isDrawerOpen(id: int) bool`

**Source:** [std/gui/init.st:792](std/gui/init.st#L792)

---

### `TabBar(tabs: array<string>) int`

**Source:** [std/gui/init.st:797](std/gui/init.st#L797)

---

### `getActiveTab(id: int) int`

**Source:** [std/gui/init.st:806](std/gui/init.st#L806)

---

### `setActiveTab(id: int, index: int) void`

**Source:** [std/gui/init.st:811](std/gui/init.st#L811)

---

### `Menu() int`

**Source:** [std/gui/init.st:816](std/gui/init.st#L816)

---

### `addMenuItem(id: int, label: string) void`

**Source:** [std/gui/init.st:821](std/gui/init.st#L821)

---

### `addMenuSeparator(id: int) void`

**Source:** [std/gui/init.st:826](std/gui/init.st#L826)

---

### `showMenu(id: int, x: float, y: float) void`

**Source:** [std/gui/init.st:831](std/gui/init.st#L831)

---

### `hideMenu(id: int) void`

**Source:** [std/gui/init.st:836](std/gui/init.st#L836)

---

### `setText(id: int, text: string) void`

**Source:** [std/gui/init.st:845](std/gui/init.st#L845)

---

### `onClick(id: int, callback: any) void`

**Source:** [std/gui/init.st:850](std/gui/init.st#L850)

---

### `onChange(id: int, callback: any) void`

**Source:** [std/gui/init.st:855](std/gui/init.st#L855)

---

### `bindClick(id: int, handler: any) void`

**Source:** [std/gui/init.st:860](std/gui/init.st#L860)

---

### `bindChange(id: int, handler: any) void`

**Source:** [std/gui/init.st:865](std/gui/init.st#L865)

---

### `bindText(id: int, format: any) int`

**Source:** [std/gui/init.st:872](std/gui/init.st#L872)

---

### `onSubmit(id: int, callback: any) void`

**Source:** [std/gui/init.st:879](std/gui/init.st#L879)

---

### `onMouseEnter(id: int, callback: any) void`

**Source:** [std/gui/init.st:884](std/gui/init.st#L884)

---

### `onMouseLeave(id: int, callback: any) void`

**Source:** [std/gui/init.st:889](std/gui/init.st#L889)

---

### `onKeyPress(id: int, callback: any) void`

**Source:** [std/gui/init.st:894](std/gui/init.st#L894)

---

### `setFontSize(id: int, size: float) void`

**Source:** [std/gui/init.st:903](std/gui/init.st#L903)

---

### `setTextColor(id: int, r: int, g: int, b: int) void`

**Source:** [std/gui/init.st:908](std/gui/init.st#L908)

---

### `setFontWeight(id: int, weight: string) void`

**Source:** [std/gui/init.st:913](std/gui/init.st#L913)

---

### `setFontFamily(id: int, family: string) void`

**Source:** [std/gui/init.st:918](std/gui/init.st#L918)

---

### `setItalic(id: int, italic: bool) void`

**Source:** [std/gui/init.st:923](std/gui/init.st#L923)

---

### `setTextAlign(id: int, align: string) void`

**Source:** [std/gui/init.st:928](std/gui/init.st#L928)

---

### `StyledTextFull(text: string, fontSize: float, r: int, g: int, b: int, weight: string, family: string) int`

**Source:** [std/gui/init.st:933](std/gui/init.st#L933)

---

### `ItalicText(text: string, fontSize: float) int`

**Source:** [std/gui/init.st:943](std/gui/init.st#L943)

---

### `MonoText(text: string, fontSize: float) int`

**Source:** [std/gui/init.st:951](std/gui/init.st#L951)

---

### `registerFontFile(family: string, path: string) void`

**Source:** [std/gui/init.st:968](std/gui/init.st#L968)

---

### `registerFontVariant(family: string, path: string, variant: string) void`

**Source:** [std/gui/init.st:973](std/gui/init.st#L973)

---

### `registerFontFromURL(family: string, url: string) void`

**Source:** [std/gui/init.st:982](std/gui/init.st#L982)

---

### `registerFontVariantFromURL(family: string, url: string, variant: string) void`

**Source:** [std/gui/init.st:987](std/gui/init.st#L987)

---

### `setDefaultFont(family: string) void`

**Source:** [std/gui/init.st:996](std/gui/init.st#L996)

---

### `setSize(id: int, width: float, height: float) void`

**Source:** [std/gui/init.st:1005](std/gui/init.st#L1005)

---

### `setPadding(id: int, all: float) void`

**Source:** [std/gui/init.st:1010](std/gui/init.st#L1010)

---

### `setMargin(id: int, all: float) void`

**Source:** [std/gui/init.st:1015](std/gui/init.st#L1015)

---

### `setBackground(id: int, r: int, g: int, b: int) void`

**Source:** [std/gui/init.st:1020](std/gui/init.st#L1020)

---

### `setBorder(id: int, width: float, r: int, g: int, b: int) void`

**Source:** [std/gui/init.st:1025](std/gui/init.st#L1025)

---

### `setBorderRadius(id: int, radius: float) void`

**Source:** [std/gui/init.st:1030](std/gui/init.st#L1030)

---

### `setShadow(id: int) void`

**Source:** [std/gui/init.st:1035](std/gui/init.st#L1035)

---

### `setVisible(id: int, visible: bool) void`

**Source:** [std/gui/init.st:1040](std/gui/init.st#L1040)

---

### `setEnabled(id: int, enabled: bool) void`

**Source:** [std/gui/init.st:1045](std/gui/init.st#L1045)

---

### `setFlex(id: int, flex: float) void`

**Source:** [std/gui/init.st:1050](std/gui/init.st#L1050)

---

### `setOpacity(id: int, opacity: float) void`

**Source:** [std/gui/init.st:1055](std/gui/init.st#L1055)

---

### `Link(text: string, path: string, router: any) int`

**Source:** [std/gui/init.st:1134](std/gui/init.st#L1134)

---

### `onMount(widgetId: int, callback: any) void`

**Source:** [std/gui/init.st:1201](std/gui/init.st#L1201)

---

### `onDestroy(widgetId: int, callback: any) void`

**Source:** [std/gui/init.st:1206](std/gui/init.st#L1206)

---

### `onUpdate(widgetId: int, callback: any) void`

**Source:** [std/gui/init.st:1211](std/gui/init.st#L1211)

---

### `triggerMount(widgetId: int) void`

**Source:** [std/gui/init.st:1216](std/gui/init.st#L1216)

---

### `triggerDestroy(widgetId: int) void`

**Source:** [std/gui/init.st:1221](std/gui/init.st#L1221)

---

### `Card(children: array<int>) int`

**Source:** [std/gui/init.st:1230](std/gui/init.st#L1230)

---

### `ElevatedCard(elevation: float, children: array<int>) int`

**Source:** [std/gui/init.st:1236](std/gui/init.st#L1236)

---

### `Divider() int`

**Source:** [std/gui/init.st:1242](std/gui/init.st#L1242)

---

### `VerticalDivider() int`

**Source:** [std/gui/init.st:1247](std/gui/init.st#L1247)

---

### `ThickDivider(thickness: float) int`

**Source:** [std/gui/init.st:1252](std/gui/init.st#L1252)

---

### `Badge(label: string) int`

**Source:** [std/gui/init.st:1257](std/gui/init.st#L1257)

---

### `setBadgeLabel(id: int, label: string) void`

**Source:** [std/gui/init.st:1262](std/gui/init.st#L1262)

---

### `Tooltip(message: string, child: int) int`

**Source:** [std/gui/init.st:1267](std/gui/init.st#L1267)

---

### `Chip(label: string) int`

**Source:** [std/gui/init.st:1274](std/gui/init.st#L1274)

---

### `setChipSelected(id: int, selected: bool) void`

**Source:** [std/gui/init.st:1279](std/gui/init.st#L1279)

---

### `isChipSelected(id: int) bool`

**Source:** [std/gui/init.st:1284](std/gui/init.st#L1284)

---

### `FAB(icon: string) int`

**Source:** [std/gui/init.st:1289](std/gui/init.st#L1289)

---

### `ProgressBar(value: float) int`

**Source:** [std/gui/init.st:1294](std/gui/init.st#L1294)

---

### `setProgress(id: int, value: float) void`

**Source:** [std/gui/init.st:1299](std/gui/init.st#L1299)

---

### `setProgressIndeterminate(id: int, indeterminate: bool) void`

**Source:** [std/gui/init.st:1304](std/gui/init.st#L1304)

---

### `CircularProgress() int`

**Source:** [std/gui/init.st:1309](std/gui/init.st#L1309)

---

### `CircularProgressValue(value: float) int`

**Source:** [std/gui/init.st:1314](std/gui/init.st#L1314)

---

### `setCircularProgress(id: int, value: float) void`

**Source:** [std/gui/init.st:1319](std/gui/init.st#L1319)

---

### `SnackBar(message: string) int`

**Source:** [std/gui/init.st:1324](std/gui/init.st#L1324)

---

### `showSnackBar(id: int) void`

**Source:** [std/gui/init.st:1329](std/gui/init.st#L1329)

---

### `hideSnackBar(id: int) void`

**Source:** [std/gui/init.st:1334](std/gui/init.st#L1334)

---

### `setSnackBarMessage(id: int, message: string) void`

**Source:** [std/gui/init.st:1339](std/gui/init.st#L1339)

---

### `Wrap(spacing: float, children: array<int>) int`

**Source:** [std/gui/init.st:1344](std/gui/init.st#L1344)

---

### `WrapCustom(spacing: float, runSpacing: float, children: array<int>) int`

**Source:** [std/gui/init.st:1350](std/gui/init.st#L1350)

---

### `ExpansionPanel(title: string, children: array<int>) int`

**Source:** [std/gui/init.st:1356](std/gui/init.st#L1356)

---

### `setExpanded(id: int, expanded: bool) void`

**Source:** [std/gui/init.st:1362](std/gui/init.st#L1362)

---

### `isExpanded(id: int) bool`

**Source:** [std/gui/init.st:1367](std/gui/init.st#L1367)

---

### `Scaffold(appBarId: int, bodyId: int) int`

**Source:** [std/gui/init.st:1372](std/gui/init.st#L1372)

---

### `ScaffoldWithFAB(appBarId: int, bodyId: int, fabId: int) int`

**Source:** [std/gui/init.st:1380](std/gui/init.st#L1380)

---

### `BottomNavBar() int`

**Source:** [std/gui/init.st:1389](std/gui/init.st#L1389)

---

### `addNavItem(id: int, icon: string, label: string) void`

**Source:** [std/gui/init.st:1394](std/gui/init.st#L1394)

---

### `getActiveNavItem(id: int) int`

**Source:** [std/gui/init.st:1399](std/gui/init.st#L1399)

---

### `setActiveNavItem(id: int, index: int) void`

**Source:** [std/gui/init.st:1404](std/gui/init.st#L1404)

---

### `FormField(label: string, inputId: int) int`

**Source:** [std/gui/init.st:1413](std/gui/init.st#L1413)

---

### `addRequired(fieldId: int, errorMsg: string) void`

**Source:** [std/gui/init.st:1418](std/gui/init.st#L1418)

---

### `addMinLength(fieldId: int, minLen: int, errorMsg: string) void`

**Source:** [std/gui/init.st:1423](std/gui/init.st#L1423)

---

### `addMaxLength(fieldId: int, maxLen: int, errorMsg: string) void`

**Source:** [std/gui/init.st:1428](std/gui/init.st#L1428)

---

### `addEmailValidation(fieldId: int, errorMsg: string) void`

**Source:** [std/gui/init.st:1433](std/gui/init.st#L1433)

---

### `getFieldError(fieldId: int) string`

**Source:** [std/gui/init.st:1438](std/gui/init.st#L1438)

---

### `Form(fields: array<int>) int`

**Source:** [std/gui/init.st:1443](std/gui/init.st#L1443)

---

### `FormWithNames(names: array<string>, fieldIds: array<int>) int`

**Source:** [std/gui/init.st:1452](std/gui/init.st#L1452)

---

### `validateForm(formId: int) bool`

**Source:** [std/gui/init.st:1463](std/gui/init.st#L1463)

---

### `resetForm(formId: int) void`

**Source:** [std/gui/init.st:1468](std/gui/init.st#L1468)

---

### `submitForm(formId: int) void`

**Source:** [std/gui/init.st:1473](std/gui/init.st#L1473)

---

### `onFormSubmit(formId: int, callback: any) void`

**Source:** [std/gui/init.st:1478](std/gui/init.st#L1478)

---

### `GestureDetector(child: int) int`

**Source:** [std/gui/init.st:1488](std/gui/init.st#L1488)

---

### `onDoubleTap(id: int, callback: any) void`

**Source:** [std/gui/init.st:1495](std/gui/init.st#L1495)

---

### `onLongPress(id: int, callback: any) void`

**Source:** [std/gui/init.st:1500](std/gui/init.st#L1500)

---

### `onDragStart(id: int, callback: any) void`

**Source:** [std/gui/init.st:1505](std/gui/init.st#L1505)

---

### `onDrag(id: int, callback: any) void`

**Source:** [std/gui/init.st:1510](std/gui/init.st#L1510)

---

### `onDragEnd(id: int, callback: any) void`

**Source:** [std/gui/init.st:1515](std/gui/init.st#L1515)

---

### `onSwipe(id: int, callback: any) void`

**Source:** [std/gui/init.st:1521](std/gui/init.st#L1521)

---

### `ErrorBoundary(children: array<int>) int`

**Source:** [std/gui/init.st:1531](std/gui/init.st#L1531)

---

### `ErrorBoundaryWithFallback(fallbackId: int, children: array<int>) int`

**Source:** [std/gui/init.st:1540](std/gui/init.st#L1540)

---

### `onError(id: int, callback: any) void`

**Source:** [std/gui/init.st:1551](std/gui/init.st#L1551)

---

### `triggerError(id: int, message: string) void`

**Source:** [std/gui/init.st:1556](std/gui/init.st#L1556)

---

### `resetError(id: int) void`

**Source:** [std/gui/init.st:1561](std/gui/init.st#L1561)

---

### `hasError(id: int) bool`

**Source:** [std/gui/init.st:1566](std/gui/init.st#L1566)

---

### `getWindowWidth() float`

**Source:** [std/gui/init.st:1575](std/gui/init.st#L1575)

---

### `getWindowHeight() float`

**Source:** [std/gui/init.st:1580](std/gui/init.st#L1580)

---

### `getOrientation() string`

**Source:** [std/gui/init.st:1585](std/gui/init.st#L1585)

---

### `getBreakpoint() string`

**Source:** [std/gui/init.st:1590](std/gui/init.st#L1590)

---

### `Responsive(mobileBuilder: any, tabletBuilder: any, desktopBuilder: any) int`

**Source:** [std/gui/init.st:1596](std/gui/init.st#L1596)

---

### `ResponsiveMD(mobileBuilder: any, desktopBuilder: any) int`

**Source:** [std/gui/init.st:1606](std/gui/init.st#L1606)

---

### `FutureBuilder(loadingId: int, successId: int, errorId: int) int`

**Source:** [std/gui/init.st:1619](std/gui/init.st#L1619)

---

### `setAsyncState(id: int, state: string) void`

**Source:** [std/gui/init.st:1628](std/gui/init.st#L1628)

---

### `getAsyncState(id: int) string`

**Source:** [std/gui/init.st:1633](std/gui/init.st#L1633)

---

### `Suspense(fallbackId: int, children: array<int>) int`

**Source:** [std/gui/init.st:1638](std/gui/init.st#L1638)

---

### `setSuspenseReady(id: int, ready: bool) void`

**Source:** [std/gui/init.st:1648](std/gui/init.st#L1648)

---

### `AnimatedContainer(duration: float, children: array<int>) int`

**Source:** [std/gui/init.st:1657](std/gui/init.st#L1657)

---

### `animateWidth(id: int, width: float) void`

**Source:** [std/gui/init.st:1663](std/gui/init.st#L1663)

---

### `animateHeight(id: int, height: float) void`

**Source:** [std/gui/init.st:1668](std/gui/init.st#L1668)

---

### `FadeTransition(duration: float, children: array<int>) int`

**Source:** [std/gui/init.st:1673](std/gui/init.st#L1673)

---

### `fadeIn(id: int) void`

**Source:** [std/gui/init.st:1679](std/gui/init.st#L1679)

---

### `fadeOut(id: int) void`

**Source:** [std/gui/init.st:1684](std/gui/init.st#L1684)

---

### `SlideTransition(direction: string, duration: float, children: array<int>) int`

**Source:** [std/gui/init.st:1690](std/gui/init.st#L1690)

---

### `slideIn(id: int) void`

**Source:** [std/gui/init.st:1696](std/gui/init.st#L1696)

---

### `slideOut(id: int) void`

**Source:** [std/gui/init.st:1701](std/gui/init.st#L1701)

---

### `ScaleTransition(duration: float, children: array<int>) int`

**Source:** [std/gui/init.st:1706](std/gui/init.st#L1706)

---

### `scaleIn(id: int) void`

**Source:** [std/gui/init.st:1712](std/gui/init.st#L1712)

---

### `scaleOut(id: int) void`

**Source:** [std/gui/init.st:1717](std/gui/init.st#L1717)

---

### `destroy(id: int) void`

**Source:** [std/gui/init.st:1726](std/gui/init.st#L1726)

---

### `destroyAll() void`

**Source:** [std/gui/init.st:1731](std/gui/init.st#L1731)

---

## Classes

### Class: `App`

**Properties:**

- `title: string`
- `width: int`
- `height: int`
- `rootWidget: int`

**Methods:**

#### `constructor(title: string, width: int, height: int) void`

#### `root(widget: int) void`

#### `run() void`

#### `quit() void`

#### `setTheme(theme: string) void`

#### `setFPS(fps: int) void`

**Source:** [std/gui/init.st:305](std/gui/init.st#L305)

---

### Class: `State`

**Properties:**

- `id: int`

**Methods:**

#### `constructor(initial: any) void`

#### `get() any`

#### `set(value: any) void`

**Source:** [std/gui/init.st:356](std/gui/init.st#L356)

---

### Class: `DerivedState`

**Properties:**

- `id: int`

**Methods:**

#### `constructor(compute: any) void`

#### `get() any`

**Source:** [std/gui/init.st:374](std/gui/init.st#L374)

---

### Class: `Signal`

**Properties:**

- `id: int`

**Methods:**

#### `constructor(initial: any) void`

#### `get() any`

#### `set(value: any) void`

#### `peek() any`

**Source:** [std/gui/init.st:400](std/gui/init.st#L400)

---

### Class: `Computed`

**Properties:**

- `id: int`

**Methods:**

#### `constructor(compute: any) void`

#### `get() any`

**Source:** [std/gui/init.st:432](std/gui/init.st#L432)

---

### Class: `Router`

**Properties:**

- `id: int`

**Methods:**

#### `constructor() void`

#### `route(path: string, builder: any) void`

#### `guard(path: string, guardFn: any) void`

#### `notFound(builder: any) void`

#### `navigate(path: string) void`

#### `back() void`

#### `forward() void`

#### `replace(path: string) void`

#### `param(name: string) string`

#### `query(name: string) string`

#### `currentPath() string`

#### `widget() int`

**Source:** [std/gui/init.st:1069](std/gui/init.st#L1069)

---

### Class: `Store`

**Properties:**

- `id: int`

**Methods:**

#### `constructor() void`

#### `get(key: string) any`

#### `set(key: string, value: any) void`

#### `subscribe(key: string, callback: any) int`

#### `unsubscribe(subscriptionId: int) void`

**Source:** [std/gui/init.st:1146](std/gui/init.st#L1146)

---

### Class: `Context`

**Properties:**

- `id: int`

**Methods:**

#### `constructor(name: string, defaultValue: any) void`

#### `provide(value: any) void`

#### `consume() any`

**Source:** [std/gui/init.st:1178](std/gui/init.st#L1178)

---
