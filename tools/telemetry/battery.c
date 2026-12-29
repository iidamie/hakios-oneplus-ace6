/* SPDX-License-Identifier: MIT */
#include "telemetry.h"
#include <stdio.h>
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>

size_t ace6_battery_sample(char *data, size_t capacity)
{
    io_service_t service = IOServiceGetMatchingService(0, IOServiceMatching("HakiosBattery"));
    if (!service) return 0;
    CFMutableDictionaryRef properties = NULL;
    kern_return_t result = IORegistryEntryCreateCFProperties(service, &properties, kCFAllocatorDefault, 0);
    IOObjectRelease(service);
    if (result != KERN_SUCCESS || !properties) return 0;
    static const char *const keys[] = {
        "CurrentCapacity", "Voltage", "Amperage", "Temperature", "IsCharging", "FullyCharged",
        "ExternalConnected", "Ace6USBStateKnown", "Ace6ChargingState", "Ace6USBAdapterType",
        "Ace6USBInputVoltage", "Ace6USBInputCurrent", "Ace6USBInputPower",
        "Ace6Cell1Voltage", "Ace6Cell2Voltage", "AppleRawMaxCapacity", "DesignCapacity", "CycleCount"
    };
    size_t used = 1;
    data[0] = '{';
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        CFStringRef key = CFStringCreateWithCString(NULL, keys[i], kCFStringEncodingUTF8);
        CFTypeRef value = key ? CFDictionaryGetValue(properties, key) : NULL;
        int64_t number;
        int valid = 0;
        if (value && CFGetTypeID(value) == CFBooleanGetTypeID()) {
            number = CFBooleanGetValue(value);
            valid = 1;
        } else if (value && CFGetTypeID(value) == CFNumberGetTypeID()) {
            valid = CFNumberGetValue(value, kCFNumberSInt64Type, &number);
        }
        if (key) CFRelease(key);
        if (!valid) continue;
        int bytes = snprintf(data + used, capacity - used, "%s\"%s\":%lld",
            used > 1 ? "," : "", keys[i], (long long)number);
        if (bytes < 0 || (size_t)bytes >= capacity - used - 2) { used = 0; break; }
        used += (size_t)bytes;
    }
    CFRelease(properties);
    if (!used) return 0;
    data[used++] = '}';
    return used;
}
#else
size_t ace6_battery_sample(char *data, size_t capacity)
{
    (void)data;
    (void)capacity;
    return 0;
}
#endif
