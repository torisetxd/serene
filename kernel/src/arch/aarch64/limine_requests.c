// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stddef.h>
#include "limine.h"
#include "arch/limine_requests.h"
#include "serene_platform.h"

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);


__attribute__((used, section(".limine_requests_start")))
static volatile LIMINE_REQUESTS_START_MARKER;


__attribute__((used, section(".limine_requests")))
static volatile struct limine_mp_request mp_request = {
    .id = LIMINE_MP_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_internal_module initrd_module = {
    .string = "initrd",
    .path = "initrd-aarch64.cpio",
    .flags = LIMINE_INTERNAL_MODULE_REQUIRED
};

__attribute__((used, section(".limine_requests_end")))
static volatile LIMINE_REQUESTS_END_MARKER;


void limine_init() {
    if (framebuffer_request.response == NULL
     || framebuffer_request.response->framebuffer_count < 1) {
        platform_catch_fire();
    }

    if (mp_request.response == NULL) {
        platform_catch_fire();
    }
}

struct limine_framebuffer* get_framebuffer() {
    return framebuffer_request.response->framebuffers[0];
}

struct limine_mp_response* get_multicore_response() {
    return mp_request.response;
}
