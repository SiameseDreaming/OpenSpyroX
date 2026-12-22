/* Only a verified Xbox profile owns persistent display settings.
 * Before the first save and during a direct warp, changes are session-only. */
unsigned requested_live,active_wide_live,detail_choice_live;
static unsigned dirty_detail_live,detail_save_error_live;
static unsigned changed_live,save_error_live,toggles_live;
static void load_display_live(void){
    detail_choice_live=dirty_detail_live=detail_save_error_live=0;
    active_wide_live=changed_live=save_error_live=toggles_live=0;
    /* A subsequent verified profile load takes precedence. */
    requested_live=!!(XVideoGetEncoderSettings() & VIDEO_WIDESCREEN);
}
void toggle_wide_live(void){
    requested_live^=1;
    changed_live=1;
    ++toggles_live;
}
#ifdef PROFILE_live
static int active_profile_live(void);
static int profile_settings_live(void);
#endif
static void save_display_live(void){
#ifdef PROFILE_live
    if((changed_live || dirty_detail_live) && active_profile_live()){
        int ok=profile_settings_live();
        save_error_live=detail_save_error_live=!ok;
        changed_live=dirty_detail_live=0;
        return;
    }
#endif
    changed_live=dirty_detail_live=0;
}
void change_detail_live(unsigned left){
    detail_choice_live=(detail_choice_live+(left?4u:1u))%5u;
    dirty_detail_live=1;
}
