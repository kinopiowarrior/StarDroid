int timer240(int argc,char**argv) {
#include "compare236/init.inc"
    check(g.stock_spell_rules240(),"stock spell rules");
    g.st.spell_wait_mask240=255;
    g.st.game->eud_enabled95=true;
    g.advance_spell_turn240();
    check(!g.stock_spell_rules240() && g.st.spell_delay240==60,"EUD spell guard");
    g.st.game->eud_enabled95=false;
    g.st.game->retail_parity240=false;
    g.advance_spell_turn240();
    check(!g.stock_spell_rules240() && g.st.spell_delay240==60,"legacy spell guard");
    g.st.game->retail_parity240=true;
    for(int elapsed: {0,4500}){
        g.st.current_frame=elapsed*16;
        g.st.spell_owner240=0;g.st.spell_wait_mask240=255;g.st.spell_delay240=60;
        for(int n=1;n<=400;n++){
            g.advance_spell_turn240();
            printf("t %d %d %u %u %u\n",elapsed,n,unsigned(g.st.spell_delay240),
                unsigned(g.st.spell_owner240),unsigned(g.st.spell_wait_mask240));
        }
    }
    g.st.current_frame=8;
    g.st.spell_delay240=3;g.st.spell_owner240=5;g.st.spell_wait_mask240=0xc4;
    auto save=save_game();
    g.st.spell_delay240=g.st.spell_owner240=g.st.spell_wait_mask240=0;
    restore_game(save);
    auto& h=*g_campaign;
    check(h.st.spell_delay240==3 && h.st.spell_owner240==5 && h.st.spell_wait_mask240==0xc4,"saved spell phase");
    for(int n=0;n<4;++n)h.advance_spell_turn240();
    check(h.st.spell_owner240==6 && h.st.spell_wait_mask240==0x84,"continued spell phase");
    puts("PASS old rules, EUD, clock, saved phase and continuation");
    return 0;
}
