#pragma once
// Explicit legacy-wire fixtures. Native UI commands always retain 32-bit IDs.
static uint16_t classic_reference93(const bwgame::unit_t* unit) {
 auto id=g_ui->get_unit_id(unit);
 if(id.index()>1700||id.generation()>31)throw std::runtime_error("Classic replay fixture requires a classic unit reference");
 return uint16_t(id.index()|(id.generation()<<11));
}
static void classic_select93(bwgame::bw_cmd& cmd,bwgame::unit_t* unit) {
 auto id=classic_reference93(unit);cmd.select(&id,1);
}
static void classic_order93(bwgame::bw_cmd& cmd,bwgame::Orders order,bwgame::xy position,bwgame::unit_t* target=nullptr) {
 cmd.begin(21);cmd.u16(position.x);cmd.u16(position.y);cmd.u16(classic_reference93(target));
 cmd.u16(int(bwgame::UnitTypes::None));cmd.u8(int(order));cmd.u8(0);cmd.end();
}
static void classic_default93(bwgame::bw_cmd& cmd,bwgame::xy position,bwgame::unit_t* target) {
 cmd.begin(20);cmd.u16(position.x);cmd.u16(position.y);cmd.u16(classic_reference93(target));
 cmd.u16(int(bwgame::UnitTypes::None));cmd.u8(0);cmd.end();
}
