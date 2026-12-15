// The codec stores the wall time remaining on a UI camera focus. Hold only
// that deadline expired when checking byte identity across a load/save.
static std::vector<uint8_t> stable_save253(){
    const auto expiry=g_ui->transmission_focus_until224;
    g_ui->transmission_focus_until224={};
    auto bytes=save_game();
    g_ui->transmission_focus_until224=expiry;
    return bytes;
}
