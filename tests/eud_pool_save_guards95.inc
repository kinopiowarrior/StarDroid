// Imported after native/runtime.cpp by the pool regression. Forge only the
// serialized descriptor, retaining valid lengths, ordering and checksum, so
// rejection exercises reference validation rather than file-integrity checks.
static void pool_save_guards95(const std::vector<uint8_t>& saved,unsigned active_sprite) {
    const auto stable=world_bytes89();const auto stable_hash=sync89();
    auto forged=[&](unsigned kind,unsigned retired_index){
        auto original=g_ui->st.eud95.pools[kind],changed=original;
        need89(!original.retired_indices.empty()&&!eud95_pool_retired95(original,retired_index),"Pool-save guard fixture has no replaceable retired entry");
        changed.retired_indices.erase(changed.retired_indices.begin());changed.retired_indices.push_back(retired_index);
        std::sort(changed.retired_indices.begin(),changed.retired_indices.end());
        std::vector<uint8_t> old_bytes,new_bytes;
        native_save::Codec old_codec(false,old_bytes,g_ui->st),new_codec(false,new_bytes,g_ui->st);
        old_codec.io(original);new_codec.io(changed);need89(old_bytes.size()==new_bytes.size(),"Forged pool descriptor changed encoded size");
        auto bytes=saved;auto end=bytes.end()-8;
        auto at=std::search(bytes.begin(),end,old_bytes.begin(),old_bytes.end());
        need89(at!=end&&std::search(at+1,end,old_bytes.begin(),old_bytes.end())==end,"Cannot uniquely locate saved pool descriptor");
        std::copy(new_bytes.begin(),new_bytes.end(),at);
        uint64_t checksum=native_save::hash_bytes(bytes.data(),bytes.size()-8);
        for(unsigned byte=0;byte<8;++byte)bytes[bytes.size()-8+byte]=uint8_t(checksum>>(8*byte));
        std::string error;try{restore_game(bytes);}catch(const std::exception& e){error=e.what();}
        need89(error.find("retired EUD pool slot")!=std::string::npos,"Forged retired native reference was not rejected by reference validation");
        need89(world_bytes89()==stable&&sync89()==stable_hash,"Rejected retired reference changed the live world");
    };
    forged(1,active_sprite);
    unsigned original_free_order=4000;
    for(const auto& order:g_ui->st.orders_container.free_list)if(order.index<4000){original_free_order=unsigned(order.index);break;}
    need89(original_free_order<4000,"No returned original order available for retired-free-list test");
    forged(3,original_free_order);
    auto& descriptor=g_ui->st.eud95.pools[0];descriptor.pending_head=descriptor.base;
    bool rejected=false;try{(void)save_game();}catch(const std::exception&){rejected=true;}
    descriptor.pending_head=0;
    need89(rejected&&world_bytes89()==stable&&sync89()==stable_hash,"Pending EUD pool registration was saved or changed the live world");
    std::cout<<"PASS forged retired active/free references rejected atomically and pending pool saves rejected\n";
}
