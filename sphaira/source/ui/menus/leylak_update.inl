// part of leylak.cpp: new versions of Leylak.

void Launcher::CheckUpdate(bool asked) {
    if (m_update == UpdateState::Checking) return;
    m_update = UpdateState::Checking;
    const auto queued = curl::Api().ToMemoryAsync(
        curl::Url{"https://api.github.com/repos/miyqwx-dev/leylak/releases/latest"},
        curl::Flags{curl::Flag_Verify},
        curl::StopToken{m_menu.GetToken()},
        curl::Header{{"Accept", "application/vnd.github+json"}},
        curl::OnComplete{[this, asked](auto& result) {
            // what was not asked for also does not complain.
            m_update = asked ? UpdateState::Failed : UpdateState::None;
            if (result.success) ParseUpdate(result.data);
            if (!asked && m_update == UpdateState::Available && m_update_told.Get() != m_update_version) m_update_tell = true;
        }});
    if (!queued) m_update = asked ? UpdateState::Failed : UpdateState::None;
}

void Launcher::ParseUpdate(std::span<const u8> json) {
    const auto doc = yyjson_read(reinterpret_cast<const char*>(json.data()), json.size(), YYJSON_READ_NOFLAG);
    if (!doc) return;
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    const auto root = yyjson_doc_get_root(doc);
    const char* tag = yyjson_get_str(yyjson_obj_get(root, "tag_name"));
    if (!tag) return;
    if (*tag == 'v') tag++;
    if (!App::GetVersionFromString(tag)) return;
    if (!App::IsVersionNewer(LEYLAK_VERSION, tag)) {
        m_update = UpdateState::Latest;
        return;
    }
    size_t i, count;
    yyjson_val* asset;
    yyjson_arr_foreach(yyjson_obj_get(root, "assets"), i, count, asset) {
        const char* name = yyjson_get_str(yyjson_obj_get(asset, "name"));
        const char* url = yyjson_get_str(yyjson_obj_get(asset, "browser_download_url"));
        if (!name || !url || std::strcmp(name, "Leylak.nro")) continue;
        m_update_version = tag;
        m_update_url = url;
        m_update = UpdateState::Available;
    }
}

void Launcher::InstallUpdate() {
    App::Push<ProgressBox>(0, i18n::get("Downloading "), "Leylak " + m_update_version, [url = m_update_url, version = m_update_version](auto pbox) -> Result {
        return main::InstallUpdate(pbox, url, version);
    }, [this](Result rc) {
        // it runs from the file that was changed, so it starts again.
        if (R_SUCCEEDED(rc)) App::ExitRestart();
        else Say("Güncellenemedi");
    });
}
