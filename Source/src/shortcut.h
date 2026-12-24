/* Shortcut icon index 0 is the first and only icon group in this executable. */
static void desktopLink(void) {
#ifdef _WIN32
    WCHAR exe[PATHLEN], dir[PATHLEN], dest[PATHLEN];
    DWORD size = GetModuleFileNameW(NULL, exe, COUNT(exe));
    if (!size || size >= COUNT(exe) || !MultiByteToWideChar(CP_UTF8, 0, root, -1, dir, PATHLEN) ||
        FAILED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, SHGFP_TYPE_CURRENT, dest))) {
        say("Could not locate program or desktop");
        return;
    }
    lstrcatW(dest, L"\\eX-dR1VE 1.7.lnk");
    if (GetFileAttributesW(dest) != INVALID_FILE_ATTRIBUTES) {
        say("Desktop link already exists. Remove it to recreate");
        return;
    }
    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE) {
        say("Shortcut service unavailable");
        return;
    }
    IShellLinkW *link = NULL;
    IPersistFile *file = NULL;
    HRESULT hr =
        CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&link);
    if (SUCCEEDED(hr))
        hr = link->lpVtbl->SetPath(link, exe);
    if (SUCCEEDED(hr))
        hr = link->lpVtbl->SetWorkingDirectory(link, dir);
    if (SUCCEEDED(hr))
        hr = link->lpVtbl->SetIconLocation(link, exe, 0);
    if (SUCCEEDED(hr))
        hr = link->lpVtbl->QueryInterface(link, &IID_IPersistFile, (void **)&file);
    if (SUCCEEDED(hr))
        hr = file->lpVtbl->Save(file, dest, TRUE);
    if (file)
        file->lpVtbl->Release(file);
    if (link)
        link->lpVtbl->Release(link);
    if (SUCCEEDED(hr)) {
        SHChangeNotify(SHCNE_CREATE, SHCNF_PATHW, dest, NULL);
        say("Created desktop link with eX icon");
    } else
        say("Could not create desktop link  %08lX", (unsigned long)hr);
    if (SUCCEEDED(init))
        CoUninitialize();
#else
    say("Desktop links are available on Windows");
#endif
}
