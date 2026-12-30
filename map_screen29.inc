/* SPDX-License-Identifier: MPL-2.0 */
static const char *const groups29[]={"DJ","TONE","COLOR","MOD","PITCH"};
static const char *const labels29[5][10]={
    {"DJ Loop","BPM Loop","Scatter","Stopper","Downer","Tape","Glide","Sync","Ko-Da-Ma","Slicer"},
    {"Filter","Super","Reso","Isolator","EQ","Comp","Wah","Warm","Center","Sub"},
    {"Vinyl","404","Cassette","Lo-Fi","Bit Crash","Radio","Noise","Drive","Dist","Fuzz"},
    {"Reverb","Chorus","J Chorus","Flanger","Phaser","Tremolo","Ha-Dou","Zan-Zou","To-Gu-Ro","SBF"},
    {"Pitch","Octave","Dual","Hyper","Ring","Auto","Vocoder","Voice","Amp","Track"}
};
static void map_title29(void) {
    mid_t(89,35,&FONT_B,"FX KEYS",PAPER);
    cv_rect(127,35,54,17,PAPER);
    mid_t(154,36,&FONT_XS,tk.k29.hold?"HOLD":"LATCH",INK);
}
static void map_screen29(void) {
    if (tk.k29.help) {
        static const char *const tips[][7]={
            {"WHITE KEYS","1-10    Select FX","11-15   Choose bank","16   Listen to pad",
             "ENV   Hold / Latch","FX   Back to pads","GLO   Next"},
            {"BLACK KEYS","1-5   Favourites","ARP + 1-5   Assign","6   Dry    7   Grab",
             "8-11   Route A-D","EDIT   On / Off","GLO   Back"}};
        for (int j=0;j<7;j++) mid_t(120,54+j*17,&FONT_XS,tips[tk.k29.help-1][j],(j&1)?FAINT:PAPER);
        return;
    }
    int bank=tk.k29.bank;
    for (int j=0;j<10;j++) {
        int i=j%5,x=j<5?26:123,y=56+i*15;
        if (y+cv_oy>=24 || y+cv_oy+14<=0) continue;
        int id=programs29[bank][j],picked=id==rack_t.id;
        int active=picked && (id?enabled11():!tk.fxOff);
        if (picked) cv_rect(x,y,91,14,active?PAPER:RULE);
        mid_t(x+10,y,&FONT_XS,padname[j],active?INK:FAINT);
        fit_t(x+22,y,68,&FONT_XS,labels29[bank][j],active?INK:PAPER);
    }
    for (int j=0;j<5;j++) {
        int x=27+j*37;
        cv_rect(x,134,35,14,j==bank?PAPER:RULE);
        mid_t(x+17,136,&FONT_T,groups29[j],j==bank?INK:PAPER);
    }
    const char *hint=tk.fxAssign?"Black 1-5   Save FX":tk.fxOff?"DRY    Black 6 on":
        !rack_t.mask?"Route    Black 8-11":"11-15 Bank    GLO Help";
    mid_t(120,151,&FONT_T,hint,FAINT);
}
