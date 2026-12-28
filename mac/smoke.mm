// Opens every step a DAW takes with the plugin: load, list, create, activate, window, close.
#import <Cocoa/Cocoa.h>
#include <dlfcn.h>
#include <clap/clap.h>
#include <cstdio>
#include <cstring>
static const void *host_ext(const clap_host_t *, const char *) { return nullptr; }
static void nop(const clap_host_t *) {}
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", #c); return 1; } printf("ok: %s\n", #c); fflush(stdout); } while (0)
int main(int argc, char **argv)
{
	@autoreleasepool {
		[NSApplication sharedApplication];
		[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
		[NSApp finishLaunching];
		void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
		if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
		auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry");
		CHECK(entry);
		CHECK(entry->init(argv[2]));
		auto *f = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
		CHECK(f);
		const uint32_t n = f->get_plugin_count(f);
		for (uint32_t i = 0; i < n; i++) printf("  %s\n", f->get_plugin_descriptor(f, i)->id);
		CHECK(n > 0);
		const clap_host_t host = { CLAP_VERSION, nullptr, "smoke", "-", "-", "1", host_ext, nop, nop, nop };
		const clap_plugin_t *p = f->create_plugin(f, &host, f->get_plugin_descriptor(f, 0)->id);
		CHECK(p);
		CHECK(p->init(p));
		CHECK(p->activate(p, 44100, 32, 512));
		auto *gui = (const clap_plugin_gui_t *)p->get_extension(p, CLAP_EXT_GUI);
		CHECK(gui);
		CHECK(gui->is_api_supported(p, CLAP_WINDOW_API_COCOA, false));
		CHECK(gui->create(p, CLAP_WINDOW_API_COCOA, false));
		uint32_t w = 0, h = 0;
		CHECK(gui->get_size(p, &w, &h));
		NSWindow *win = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, w, h) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
		[win makeKeyAndOrderFront:nil];
		[NSApp activateIgnoringOtherApps:YES];
		clap_window_t cw = {}; cw.api = CLAP_WINDOW_API_COCOA; cw.cocoa = (__bridge void *)[win contentView];
		CHECK(gui->set_parent(p, &cw));
		CHECK(gui->show(p));
		NSDate *end = [NSDate dateWithTimeIntervalSinceNow:8];
		while ([end timeIntervalSinceNow] > 0)
			while (NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.02] inMode:NSDefaultRunLoopMode dequeue:YES])
				[NSApp sendEvent:e];
		CHECK(gui->get_size(p, &w, &h));
		printf("window %ux%u\n", w, h);
		char cmd[256]; snprintf(cmd, sizeof cmd, "screencapture -x -o -l%ld window.png || screencapture -x window.png", (long)[win windowNumber]);
		system(cmd);
		gui->destroy(p); p->deactivate(p); p->destroy(p); entry->deinit();
		puts("smoke test passed");
	}
	return 0;
}
