/* SPDX-License-Identifier: MPL-2.0
 * A kit is a folder of WAVs. The browser owns row paths until we finish.
 * Only vacant slots are staged, so a failed read can discard the whole batch. */
static int kitcmp24(const char *a,const char *b) {
    while (*a && *a==*b) {++a;++b;}
    return (uint8_t)*a-(uint8_t)*b;
}
static void import24(int confirm) {
    if (!tk.connected || !plat_drive_usb()) {app_say("Connect USB","");return;}
    if (br.offset || br.more || br.partial) {app_say("Use smaller folder","");return;}
    if (br.active) {app_say("Scanning","");return;}
    if (tk.play || tk.rec || tk.arp || tk.keys || voices_on) {app_say("Stop first","");return;}
    int rows[16],ids[16],n=0,free=0;
    for (int i=0;i<tk.count;i++) if (!br.isdir[i]) {
        if (n==16) {app_say("Max 16 WAV files","");return;}
        int k=n++;
        while (k && kitcmp24(leaf_t(row_t(rows[k-1])),leaf_t(row_t(i)))>0) {
            rows[k]=rows[k-1];--k;
        }
        rows[k]=i;
    }
    for (int i=0;i<16;i++) {
        int id=(TARGET_T+i)&15;
        if (!ramclip[id].len && !locked15(id)) ids[free++]=id;
    }
    if (!n || free<n) {app_say(n?"Not enough pads":"No WAV files","");return;}
    if (!confirm) {
        char label[8];cpy_t(num_t(label,n)," WAV",5);
        tk.replace=B_FX+1;
        app_say("FX again: kit",label);
        tk.notice=plat_ms()+3000;
        return;
    }
    int saved=tk.file;
    stop_cue();
    busy_t=1;
    silence_t();
    uint8_t lo[16],hi[16];
    const char *why=0;
    int j=0;
    for (;j<n;j++) {
        int id=ids[j];
        tk.file=rows[j];
        FIL f;
        ReaderT r;
        char status[20]="Kit / ";
        cpy_t(status+6,padname[j],3);
        activity_t(status);
        if (!plat_drive_usb() || f_open(&f,row_t(tk.file),FA_READ)!=FR_OK) {why="Open failed";break;}
        lo[j]=song.start[id];hi[j]=song.end[id];
        why=wav_open_t(&f,&r);
        if (!why) why=decode_t(&f,id,r,1);
        f_close(&f);
        if (why) break;
    }
    tk.file=saved;
    if (why) {
        while (j>0) {
            int id=ids[--j];
            ramclip[id]=(Clip){0};
            song.start[id]=lo[j];song.end[id]=hi[j];
        }
        busy_t=0;
        app_say("Kit cancelled",why);
        return;
    }
    for (int i=0;i<n;i++) {
        int id=ids[i];
        song.mode[id]=SHOT;
        mix15.level[id]=85; mix15.tune[id]=0;
        assign_group(id,0);
        changed_t[LANE(id)]=1;
    }
    G(HUE)=0;
    commit_pad(ids[0]);
    app_say("Kit loaded",padname[n-1]);
}
