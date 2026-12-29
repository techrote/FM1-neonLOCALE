/* SPDX-License-Identifier: GPL-3.0-only */
/* The browser is a keyboard and a pair of speakers. All notes, including
 * demo performances, pass through the normal input and render paths. */
#define DINGHY_HOST 1
#define DINGHY_DEVICE_SAVE_TEST 1
#define main host_unused_main
#include "../../firmware/src/dinghy.c"
#undef main

#define EXPORT(name) __attribute__((export_name(#name))) name
static int32_t output[2 * HALF_FRAMES];
static uint32_t owed;
/* The sounds of the places, as they lie in the flash. The page fills this
 * before init; a page without them leaves the places silent. */
static _Alignas(4) uint8_t samples[SG_AMB_BYTES];

static void tick(void)
{
    host_ticks = ++fm1_ms * 24000u;
    br_app_tick();
}

/* The host journal uses the same checksums and two-phase commits. A
 * browser may restore only this buffer, never a running WASM heap. */
uint8_t *EXPORT(storage)(void) { return sg_flash; }
unsigned EXPORT(storage_bytes)(void) { return sizeof sg_flash; }
unsigned EXPORT(serial)(void) { return sg_store.serial; }

uint8_t *EXPORT(ambience)(void) { return samples; }
unsigned EXPORT(ambience_bytes)(void) { return sizeof samples; }

int EXPORT(init)(unsigned restored, unsigned opening)
{
    sg_amb_flash = samples;
    if (!host_init_resources()) return 0;
    memset(host_project_flash, 0xff, sizeof host_project_flash);
    if (!restored) memset(sg_flash, 0xff, sizeof sg_flash);
    if(opening && opening<=SG_SCENES) sg_drawn=(int)opening-1;
    br_app_init();
    fm1_ms = 5000;
    for (unsigned i=0; i<100; ++i) tick();
    return FS;
}

/* The very first audio block contains the attack of the count. */
int32_t *EXPORT(buffer)(void) { return output; }
int32_t *EXPORT(render)(void)
{
    memset(output, 0, sizeof output);
    app_audio(output, HALF_FRAMES);
    owed += HALF_FRAMES * 1000u;
    while (owed >= FS) { owed -= FS; tick(); }
    return output;
}

uint32_t EXPORT(frames)(void) { return HALF_FRAMES; }
uint16_t *EXPORT(screen)(void) { return fb; }
void EXPORT(turn)(unsigned knob, int delta)
{
    if (knob <= ENC_PRESETS) host_encoder[knob] += br_clip(delta,-160,160);
}
/* The three buttons go to the last sound on that lane and raise its
 * shelf. ALGORITHM belongs to the selected sound on every page. */
void EXPORT(part)(unsigned p)
{
    if (p<3 && sg.live && !sg.pressing && !sg.guide) {
        sg_select_instrument(SG_TONES*p+sg_user.tone[sg_user.selected][p]);
    }
}
/* A picture of the shelf names its track and its sound together. */
void EXPORT(pick)(unsigned p, unsigned tone)
{
    if (p<3 && tone<SG_TONES && sg.live && !sg.pressing && !sg.guide) sg_select_instrument(SG_TONES*p+tone);
}
void EXPORT(level)(int target)
{
    if(sg.page!=SG_MIX || sg.pressing || sg.guide) return;
    int delta=target-(127-sg_saved.attenuation);
    sg_level_turn(target<=0?-43:target>=127?43:(delta+(delta<0?-1:1))/3);
}
/* The page has a button for each place. FM-1 goes there through ENV. */
void EXPORT(place)(unsigned p)
{
    if (p<SG_SCENES && sg.live && !sg.pressing && !sg.guide && p!=sg.dial.scene) {
        sg_home();
        sg_scene((int)p-(int)sg.dial.scene);
    }
}
void EXPORT(shape)(int target)
{
    if (!sg.live || sg.pressing || sg.guide) return;
    int v=br_clip(target,-SG_SHAPE,SG_SHAPE);
    int8_t *dial=sg_shape(sg_user.selected,sg_lane());
    /* A pointer has an absolute position and can cross the detent
     * entirely between two browser events. */
    if (*dial*v<0) sg_turn_shape(-*dial);
    if (*dial!=v) sg_turn_shape(v-*dial);
}
/* The browser has a dedicated fader. It works on every page. Keep the filter's stop at open. */
void EXPORT(sweep)(int target)
{
    int delta=br_clip(target,0,127)-(int)sg_filter();
    if(!delta || sg.pressing || sg.guide) return;
    br_encoder_speed[4].initialized=0;
    sg_filter_turn(delta);
}
void EXPORT(button)(unsigned id, unsigned down)
{
    if (id > BTN_REC) return;
    unsigned bit = 1u << id;
    if (down) { host_pressed |= bit & ~fm1_in.buttons; fm1_in.buttons |= bit; }
    else { host_released |= bit & fm1_in.buttons; fm1_in.buttons &= ~bit; }
}
void EXPORT(key)(unsigned k, unsigned down)
{
    if (k >= 27) return;
    unsigned bit = 1u << k;
    host_note_tick[k] = host_ticks;
    if (down) { host_note_pressed |= bit & ~fm1_in.notes; fm1_in.notes |= bit; }
    else fm1_in.notes &= ~bit;
    host_note_stamped = fm1_in.notes;
}

/* Mirror the four controls at their actual positions. */
unsigned *EXPORT(state)(void)
{
    static unsigned data[52];
    unsigned lane = sg_lane(), scene = sg.dial.scene;
    data[0]=br_playing; data[1]=scene; data[2]=lane; data[3]=sg.page;
    data[4]=sg.pos; data[5]=sg.hand; data[6]=sg.tape.on && sg.performing!=SG_COUNTING; data[7]=0;
    for(unsigned i=0;i<4;i++) data[7]|=(unsigned)sa.win[i]<<(i*4);
    data[8]=sg.take.count; data[9]=!sg.hidden; data[10]=sg.cued?2:sg.pressing;
    data[11]=sg_filter(); data[12]=sg.tempo; data[13]=sg_octave(scene,lane)+1;
    data[14]=sg_user.tone[scene][lane]; data[15]=fm1_in.notes;
    for(unsigned k=0;k<4;k++)
        data[16+k] = *sg_control(sg.page,k);
    data[20]=sg_kept(); data[21]=sg.tape.round; data[22]=sg.now.bar;
    data[23]=sg.dial.drift; data[24]=sg_shelves(); data[25]=sg.guide;
    data[26]=sg_phrase_bars(); data[27]=sg.cursor;
    data[28]=sg.now.twist[1]; data[29]=sg.now.twist[2]; data[30]=sg.now.twist[3];
    data[31]=sg.now.scene;
    data[32]=!sg.dial.drift || sg.cued || sg.pressing?0:
        sg.performing==SG_PLAYING && sg_taught(&sg.now) && (sg.now.twist[3]&15)?4:
        sg.ready && sg_taught(&sg.next)?3:
        sg_favourite()->gap[0]?2:sg_ear.recent[0].gap[0]?1:0;
    data[33]=sg_lamp();
    data[34]=sg.now.detail.form;
    data[35]=sg.performing==SG_PLAYING && !sg.cued && !sg.pressing?sg.now.clock:0;
    data[36]=sg.ready?sg.next.detail.form:0;
    data[37]=sg.ready>1?sg.ahead.detail.form:0;
    data[38]=0;
    for(unsigned i=0;i<SG_THEMES;i++) if(sg_saved.bank[scene][i].weight) data[38]|=1u<<i;
    data[39]=sg_return_light();
    data[40]=sg.now.twist[0]==SG_SONG?sg.now.course.order%4+1:0;
    data[41]=sg_tracks[lane].locked;
    data[42]=SG_SHAPE+*sg_shape(scene,lane);
    data[43]=!sg_undo_ready() ? 0 : sg.song==SG_CLEARED ? 1 : sg.undo;
    data[44]=sg.cued && sg.performing==SG_PLAYING;
    data[45]=sg_store.blocked?2:sg_store.changed;
    data[46]=sg.browse;
    data[47]=sg_scale_root();
    data[48]=sa.rise;
    data[49]=sg_amb_here();
    data[50]=sg_scale_notes();
    data[51]=127-sg_saved.attenuation;
    return data;
}
unsigned EXPORT(state_size)(void) { return 52; }

const char *EXPORT(tone)(unsigned place,unsigned part,unsigned choice)
{
    return place<4 && part<3 && choice<3 ? sg_tones[place][part][choice].bank.name : "";
}
