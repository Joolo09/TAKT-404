/* SPDX-License-Identifier: MPL-2.0
 * 201 signed PCM samples. Middle column corresponds to the focused edge.
 */
static void zoom_screen28(void) {
    const Clip *c=ramclip+ID_T;
    int mark=chop.mark[chop.part+chop.edge];
    char s[20];
    cpy_t(s,chop.edge?"OUT  ":"IN   ",6);
    num_t(s+5,mark);
    mid_t(120,54,&FONT_XS,s,PAPER);
    if (cv_oy+73<24 && cv_oy+151>=0) {
        cv_rect(19,111,203,1,gray_t(6));
        for (int j=-3;j<=3;j++) cv_rect(120+30*j,80,1,63,RULE);
        int prev=-1;
        for (int x=20;x<=220;x++) {
            int k=mark+x-120;
            if (k<0 || k>=c->len) {prev=-1;continue;}
            int y=111-(c->data[k]*34/32768);
            int top=prev<0 || y<prev?y:prev;
            int h=prev<0?1:magnitude16(y-prev)+1;
            uint16_t color=k>=chop.mark[chop.part] && k<chop.mark[chop.part+1]?PAPER:FAINT;
            cv_rect(x,top,1,h,color);
            cv_pset(x,top-1,blend_t(INK,color,105));
            cv_pset(x,top+h,blend_t(INK,color,105));
            prev=y;
        }
        for (int y=78;y<148;y+=4) cv_rect(120,y,1,2,PAPER);
        cv_rect(116,73,9,2,PAPER);
        cv_rect(118,75,5,2,PAPER);
        cv_rect(118,145,5,2,PAPER);
        cv_rect(116,147,9,2,PAPER);
    }
    mid_t(120,153,&FONT_T,"ALGO 1 fr   GLO zero   ARP out",FAINT);
}
