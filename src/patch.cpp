#include "patch.h"
#include "offsets.h"
#include <mach/mach.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <libkern/OSCacheControl.h>
#include <string.h>
#include <stdio.h>
#include <map>
#include <vector>
#include <string>

static const mach_header_64 *g_hdr = nullptr;
static intptr_t g_slide = 0;
static std::map<uint64_t, std::vector<uint8_t>> g_backup;
static std::string g_err;
static void set_err(const char *s) { g_err = s ? s : ""; }
const char *ywp_last_error(void) { return g_err.c_str(); }

static bool find_ywp(void) {
  uint32_t n = _dyld_image_count();
  for (uint32_t i = 0; i < n; i++) {
    const char *name = _dyld_get_image_name(i);
    if (!name) continue;
    const char *base = strrchr(name, '/');
    base = base ? base + 1 : name;
    if (strcmp(base, "YWP") != 0) continue;
    g_hdr = (const mach_header_64 *)_dyld_get_image_header(i);
    g_slide = _dyld_get_image_vmaddr_slide(i);
    return g_hdr != nullptr;
  }
  set_err("YWP not found");
  return false;
}

static uint64_t fileoff_to_runtime(uint64_t file_off) {
  if (!g_hdr) return 0;
  const uint8_t *p = (const uint8_t *)g_hdr + sizeof(mach_header_64);
  for (uint32_t i = 0; i < g_hdr->ncmds; i++) {
    const load_command *lc = (const load_command *)p;
    if (lc->cmd == LC_SEGMENT_64) {
      const segment_command_64 *seg = (const segment_command_64 *)p;
      if (seg->filesize > 0 && file_off >= seg->fileoff &&
          file_off < seg->fileoff + seg->filesize)
        return (uint64_t)g_slide + seg->vmaddr + (file_off - seg->fileoff);
    }
    p += lc->cmdsize;
  }
  return (uint64_t)(uintptr_t)g_hdr + file_off;
}

static bool safe_read(uint64_t addr, void *buf, size_t len) {
  vm_size_t out = 0;
  return vm_read_overwrite(mach_task_self(), (vm_address_t)addr, (vm_size_t)len,
                           (vm_address_t)buf, &out) == KERN_SUCCESS && out == len;
}

static bool safe_write(uint64_t addr, const void *bytes, size_t len, bool do_backup) {
  if (!addr || !len || len > 64) { set_err("bad addr"); return false; }
  uint8_t probe[64];
  if (!safe_read(addr, probe, len)) { set_err("read fail"); return false; }
  if (do_backup && g_backup.find(addr) == g_backup.end())
    g_backup[addr] = std::vector<uint8_t>(probe, probe + len);
  vm_address_t page = (vm_address_t)(addr & ~((uint64_t)PAGE_MASK));
  kern_return_t kr = vm_protect(mach_task_self(), page, PAGE_SIZE * 2, FALSE,
                                VM_PROT_READ | VM_PROT_WRITE | VM_PROT_EXECUTE);
  if (kr != KERN_SUCCESS) {
    char b[48]; snprintf(b, sizeof(b), "vm_protect fail %d", (int)kr);
    set_err(b); return false;
  }
  memcpy((void *)(uintptr_t)addr, bytes, len);
  vm_protect(mach_task_self(), page, PAGE_SIZE * 2, FALSE, VM_PROT_READ | VM_PROT_EXECUTE);
  sys_icache_invalidate((void *)(uintptr_t)addr, len);
  set_err("ok");
  return true;
}

bool ywp_patch_init(void) {
  if (g_hdr) return true;
  return find_ywp();
}

static bool patch_hex(uint64_t off, const char *hex, bool enable) {
  if (!enable) {
    uint64_t addr = fileoff_to_runtime(off);
    auto it = g_backup.find(addr);
    if (it == g_backup.end()) { set_err("no backup"); return false; }
    return safe_write(addr, it->second.data(), it->second.size(), false);
  }
  size_t n = strlen(hex) / 2;
  std::vector<uint8_t> buf(n);
  for (size_t i = 0; i < n; i++) {
    unsigned v = 0; sscanf(hex + i * 2, "%2x", &v); buf[i] = (uint8_t)v;
  }
  if (!ywp_patch_init()) return false;
  return safe_write(fileoff_to_runtime(off), buf.data(), n, true);
}

bool ywp_apply_named(const char *name, bool enable) {
  if (!name || !ywp_patch_init()) return false;
  if (!strcmp(name, "onepan")) return patch_hex(ywp::off::HP, "49010A4B", enable);
  if (!strcmp(name, "invincible")) return patch_hex(ywp::off::Invincible, "E0031FAA", enable);
  if (!strcmp(name, "skill")) return patch_hex(ywp::off::Skill, "E103261E", enable);
  if (!strcmp(name, "fever")) return patch_hex(ywp::off::Fever, "E8031F2A", enable);
  if (!strcmp(name, "bonus")) return patch_hex(ywp::off::Bonus, "3F00086B", enable);
  if (!strcmp(name, "nodrop")) return patch_hex(ywp::off::NoDrop, "00008052", enable);
  if (!strcmp(name, "straight")) return patch_hex(ywp::off::Straight, "E203271E", enable);
  if (!strcmp(name, "result_skip")) return patch_hex(ywp::off::ResultSkip, "1F040071", enable);
  if (!strcmp(name, "speed3")) {
    bool ok = true;
    ok &= patch_hex(ywp::off::SpeedCave + 0x00, "0008611E", enable);
    uint32_t w = (0x1E601000u | (0x08u << 13) | 2u);
    uint8_t b[4] = {(uint8_t)w, (uint8_t)(w >> 8), (uint8_t)(w >> 16), (uint8_t)(w >> 24)};
    if (enable) ok &= safe_write(fileoff_to_runtime(ywp::off::SpeedCave + 0x04), b, 4, true);
    else {
      uint64_t a = fileoff_to_runtime(ywp::off::SpeedCave + 0x04);
      auto it = g_backup.find(a);
      if (it != g_backup.end()) ok &= safe_write(a, it->second.data(), it->second.size(), false);
    }
    ok &= patch_hex(ywp::off::SpeedCave + 0x08, "0008621E", enable);
    ok &= patch_hex(ywp::off::SpeedCave + 0x0C, "872B1914", enable);
    ok &= patch_hex(ywp::off::SpeedJump, "77D4E617", enable);
    return ok;
  }
  set_err("unknown");
  return false;
}
