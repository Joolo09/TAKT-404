/* SPDX-License-Identifier: MPL-2.0
 * Find the closest zero or change of sign in a 5 ms radius without
 * violating adjacent 256-frame cuts. The marker is the first frame of
 * the next slice. An exclusive end at clip length is never dereferenced.
 */
static int zero_edge28(int j) {
    const Clip *c=ramclip+ID_T;
    int old=chop.mark[j],lo=j?chop.mark[j-1]+256:origin16();
    int hi=j==chop.parts?origin16()+chop_width():chop.mark[j+1]-256;
    int radius=c->hz/200;
    for (int d=0;d<=radius;d++) {
        int best=-1,score=65537;
        for (int dir=-1;dir<=1;dir+=2) {
            int k=old+dir*d;
            if (k<lo || k>hi) continue;
            int a=c->data[k?k-1:0],b=c->data[k<c->len?k:c->len-1];
            if (b && !((a<0 && b>0) || (a>0 && b<0))) continue;
            int s=magnitude16(a)+magnitude16(b);
            if (s<score) {best=k;score=s;}
        }
        if (best>=0) {chop.mark[j]=best;return 1;}
    }
    return 0;
}
static void snap_zero28(void) {
    int ok;
    if (chop.edit) ok=zero_edge28(chop.part+chop.edge);
    else {
        ok=zero_edge28(chop.part);
        ok+=zero_edge28(chop.part+1);
    }
    if (!ok) app_say("No zero within 5 ms","");
    else if (!chop_vacant(chop.dst)) suggest_chop(chop.dst);
}
