// CipherGB — Created by Jacob Hodgkins
#include "FileDialog.hpp"
#include <dlfcn.h>
namespace cipher {
std::string choose_rom_file() {
    // GTK3 native desktop dialog loaded dynamically to avoid a build-time GTK dependency.
    void* gtk = dlopen("libgtk-3.so.0", RTLD_NOW | RTLD_LOCAL);
    void* glib = dlopen("libglib-2.0.so.0", RTLD_NOW | RTLD_LOCAL);
    if(!gtk || !glib) {
        if(gtk) dlclose(gtk);
        if(glib) dlclose(glib);
        return {};
    }
    auto init = reinterpret_cast<int(*)(int*, char***)>(dlsym(gtk,"gtk_init_check"));
    auto dialog_new = reinterpret_cast<void*(*)(const char*, void*, int, const char*, ...)>(dlsym(gtk,"gtk_file_chooser_dialog_new"));
    auto run = reinterpret_cast<int(*)(void*)>(dlsym(gtk,"gtk_dialog_run"));
    auto get_filename = reinterpret_cast<char*(*)(void*)>(dlsym(gtk,"gtk_file_chooser_get_filename"));
    auto destroy = reinterpret_cast<void(*)(void*)>(dlsym(gtk,"gtk_widget_destroy"));
    auto free_fn = reinterpret_cast<void(*)(void*)>(dlsym(glib,"g_free"));
    auto pending = reinterpret_cast<int(*)(void)>(dlsym(gtk,"gtk_events_pending"));
    auto iterate = reinterpret_cast<int(*)(int)>(dlsym(gtk,"gtk_main_iteration_do"));
    auto filter_new = reinterpret_cast<void*(*)()>(dlsym(gtk,"gtk_file_filter_new"));
    auto filter_name = reinterpret_cast<void(*)(void*, const char*)>(dlsym(gtk,"gtk_file_filter_set_name"));
    auto filter_pattern = reinterpret_cast<void(*)(void*, const char*)>(dlsym(gtk,"gtk_file_filter_add_pattern"));
    auto add_filter = reinterpret_cast<void(*)(void*,void*)>(dlsym(gtk,"gtk_file_chooser_add_filter"));
    std::string result;
    if(init && dialog_new && run && get_filename && destroy && free_fn && pending && iterate && init(nullptr,nullptr)) {
        // GTK_RESPONSE_CANCEL=-6, GTK_RESPONSE_ACCEPT=-3; GTK_FILE_CHOOSER_ACTION_OPEN=0.
        void* d = dialog_new("Open Game Boy / Game Boy Color ROM", nullptr, 0,
                             "_Cancel", -6, "_Open", -3, nullptr);
        if(d) {
            if(filter_new && filter_name && filter_pattern && add_filter) {
                void* filter = filter_new();
                filter_name(filter,"Game Boy / Game Boy Color ROMs and ZIP archives");
                filter_pattern(filter,"*.gb");
                filter_pattern(filter,"*.gbc");
                filter_pattern(filter,"*.gbx");
                filter_pattern(filter,"*.GBX");
                filter_pattern(filter,"*.GBC");
                filter_pattern(filter,"*.GB");
                filter_pattern(filter,"*.zip");
                filter_pattern(filter,"*.ZIP");
                filter_pattern(filter,"*.Zip");
                add_filter(d,filter);
                void* all = filter_new();
                filter_name(all,"All files"); filter_pattern(all,"*"); add_filter(d,all);
            }
            if(run(d)==-3) {
                char* name = get_filename(d);
                if(name) { result = name; free_fn(name); }
            }
            destroy(d);
            while(pending()) iterate(0);
        }
    }
    dlclose(glib);
    // Keep GTK loaded until process exits, so type-system objects are safe across reopenings.
    // Deliberately do not dlclose(gtk) after GTK initialization.
    return result;
}
}
