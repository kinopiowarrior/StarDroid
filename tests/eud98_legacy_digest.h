// Frozen schema10 projection shared by immutable97 exporter and98 reader.
// Includes all saved native/campaign/presentation state; host_name98 did not exist.
static uint64_t legacy_digest98() {
    std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);codec.version=10;
    codec.world();
    // Restoring a saved game intentionally disables framezero recording.
    // Compare all persisted values with this local recorder switch normalized.
    const bool recording=g_ui->rep_on;g_ui->rep_on=false;codec.presentation(*g_ui,g_campaign);g_ui->rep_on=recording;
    return native_save::hash(bytes);
}
