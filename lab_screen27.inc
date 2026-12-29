/* SPDX-License-Identifier: MPL-2.0 */
static void lab_dials27(void) {
    static const char *const labels[]={"Time","Peak","In ms","Out ms"};
    static const char *const peaks[]={"Off","-12dB","-9dB","-6dB","-3dB","-1dB"};
    for (int k=0;k<4;k++) {
        char value[14];
        int x=33+58*k,hot=k==tk.focus;
        if (!k) cpy_t(num_t(value,ratio27()),"%",2);
        else if (k==1) cpy_t(value,peaks[lab27.norm],14);
        else num_t(value,lab27.fade[k-2]);
        cv_rect(x-23,193,46,2,hot?PAPER:RULE);
        if (hot) cv_rect(x-23,200,46,17,PAPER);
        mid_t(x,201,&FONT_XS,value,hot?INK:PAPER);
        mid_t(x,218,&FONT_XS,labels[k],hot?PAPER:FAINT);
    }
}
static void lab_screen27(void) {
    if (lab27.saving && lab27.saving!=3) {
        char label[10];
        cpy_t(num_t(label,cue.written*100/ear.limit),"%",2);
        mid_t(120,63,&FONT_XS,lab27.path+9,PAPER);
        mid_t(120,86,&FONT_M,label,PAPER);
        cv_rect(40,119,160,4,RULE);
        cv_rect(40,119,cue.written*160/ear.limit,4,PAPER);
        mid_t(120,144,&FONT_XS,"HOME to cancel",FAINT);
        return;
    }
    if (lab27.help) {
        mid_t(120,55,&FONT_XS,"ALGO grid   SELECT fine",PAPER);
        mid_t(120,71,&FONT_XS,"OCT+ slice   OCT- 100%",FAINT);
        mid_t(120,87,&FONT_XS,"FX reverse   ENV trim",PAPER);
        mid_t(120,103,&FONT_XS,"REC dry   PLAY wet",FAINT);
        mid_t(120,119,&FONT_XS,"PRESET pad   SEL keep",PAPER);
        mid_t(120,135,&FONT_XS,"SAVE x2   USB WAV",FAINT);
        mid_t(120,151,&FONT_T,"SEQ loop   ARP DC   GLO back",PAPER);
        return;
    }
    char info[24]="Part ";
    cpy_t(info+5,padname[chop.part],3);
    mid_t(67,56,&FONT_XS,lab27.part?info:"Whole",PAPER);
    cv_rect(96,60,1,8,RULE);
    mid_t(120,56,&FONT_XS,lab27.reverse?"REV":"FWD",lab27.reverse?PAPER:FAINT);
    cv_rect(144,60,1,8,RULE);
    mid_t(171,56,&FONT_XS,lab27.trim?"AUTO":"TRIM",lab27.trim?PAPER:FAINT);
    int index=ear.playing && ear.limit?(int)(ear.read*96/ear.limit):-1;
    if (cv_oy+72<24 && cv_oy+121>=0) {
        cv_rect(24,96,191,1,RULE);
        for (int i=0;i<96;i++) {
            int h=tk.peaks[(lab27.ready?96:0)+(lab27.reverse && !lab27.ready && index<0?95-i:i)];
            cv_rect(24+i*2,96-h,1,2*h+1,index>=0 && i>index?FAINT:PAPER);
        }
        if (index>=0) {
            cv_rect(23+2*index,72,3,49,INK);
            cv_rect(24+2*index,72,1,49,PAPER);
        }
    }
    int rate=ramclip[ID_T].hz;
    int total=target27();
    if (lab27.grid) cpy_t(num_t(info,lab27.grid)," x 1/16",8);
    else cpy_t(num_t(info,(int)((1000.f/rate)*total+.5f))," ms",4);
    // Leave space for four/five-digit lengths and the DC badge.
    int compact=lab27.dc28 && text_w(&FONT_B,info)>78;
    mid_t(lab27.dc28?87:74,123,compact?&FONT_XS:&FONT_B,info,PAPER);
    int dst=lab27.dst,g=factor27();
    cpy_t(info,"Pad ",5);
    cpy_t(info+4,padname[dst],3);
    if (g>1) cpy_t(info+6," *",3);
    cv_rect(133,123,72,17,g?PAPER:RULE);
    mid_t(169,123,&FONT_B,info,g?INK:FAINT);
    if (lab27.dc28) {
        cv_rect(25,123,20,16,RULE);
        mid_t(35,125,&FONT_T,"DC",PAPER);
    }
    const char *hint=lab27.loop28?(lab27.refresh28?"Updating...":lab27.ready?"WET LOOP   SEQ stop":"DRY LOOP   SEQ stop"):index>=0?(lab27.ready?"WET   /   PLAY":"DRY   /   REC"):
        !g?(locked15(dst)?"Protected":ramclip[dst].len?"Busy   /   SAVE WAV":"Track full   /   SAVE"):
        total<256?"Min 256 frames":lab27.ready?"SEL keep   SAVE WAV":"PLAY hear   GLO help";
    mid_t(120,148,&FONT_XS,hint,FAINT);
}
