#pragma once

#include <stddef.h>
#include <stdint.h>

namespace esjoy {

struct TouchPoint {
    bool active = false;
    uint8_t id = 0;
    uint16_t x = 0, y = 0;
};

// Surface contacts are independent of the physical touchpad click.
// The Bluetooth report starts at the report ID, after the HID 0xA1 prefix.
// Layout: https://github.com/torvalds/linux/blob/master/drivers/hid/hid-playstation.c
class Touchpad {
public:
    const TouchPoint& point(unsigned i) const {
        static const TouchPoint inactive{};
        return i < 2 ? points_[i] : inactive;
    }
    unsigned count() const { return unsigned(points_[0].active) + unsigned(points_[1].active); }
    uint32_t samples() const { return samples_; }
    uint32_t invalid() const { return invalid_; }
    uint32_t clamped() const { return clamped_; }

    void reset() {
        points_[0] = points_[1] = TouchPoint{};
        samples_ = invalid_ = clamped_ = 0;
    }

    bool update(const uint8_t* report, size_t len) {
        if (!report) return false;
        if (len == 10 && report[0] == 0x01) {
            const bool hadContacts = count() != 0;
            reset();
            return hadContacts;
        }
        if (len != 78 || report[0] != 0x11 || !(report[1] & 0x80)) return false;
        const unsigned n = report[35];
        if (n > 4) {
            ++invalid_;
            return false;
        }
        if (!n) return false; // No fresh sample. Keep both contacts.

        const TouchPoint before[2] = {points_[0], points_[1]};
        for (unsigned k = 0; k < n; ++k) {
            // Each sample has a counter followed by two four-byte contacts.
            const uint8_t* sample = report + 36 + 9 * k;
            track(sample + 1);
            ++samples_;
        }
        // Intermediate samples help track fingers. Only the final pair is visible.
        return changed(before[0], points_[0]) || changed(before[1], points_[1]);
    }

private:
    TouchPoint points_[2];
    uint32_t samples_ = 0, invalid_ = 0, clamped_ = 0;

    static bool changed(const TouchPoint& a, const TouchPoint& b) {
        return a.active != b.active || (a.active && (a.id != b.id || a.x != b.x || a.y != b.y));
    }

    static bool duplicateIds(const TouchPoint* pair) {
        return pair[0].active && pair[1].active && pair[0].id == pair[1].id;
    }

    static int32_t distanceSquared(const TouchPoint& a, const TouchPoint& b) {
        if (!a.active || !b.active) return 0;
        const int32_t dx = int32_t(a.x) - b.x;
        const int32_t dy = int32_t(a.y) - b.y;
        return dx * dx + dy * dy;
    }

    TouchPoint decode(const uint8_t* p) {
        TouchPoint t;
        if (p[0] & 0x80) return t;
        t.active = true;
        t.id = p[0] & 0x7F;
        t.x = uint16_t(p[1]) | (uint16_t(p[2] & 15) << 8);
        t.y = uint16_t(p[2] >> 4) | (uint16_t(p[3]) << 4);
        if (t.x > 1919 || t.y > 941) {
            ++clamped_; // Count the contact once even when both axes exceed their limits.
            if (t.x > 1919) t.x = 1919;
            if (t.y > 941) t.y = 941;
        }
        return t;
    }

    void track(const uint8_t* data) {
        const TouchPoint next[2] = {decode(data), decode(data + 4)};
        // Some controllers give both fingers the same ID. In that case choose
        // the pairing with the least movement, keeping report order on ties.
        if (duplicateIds(next) || duplicateIds(points_)) {
            const int32_t direct = distanceSquared(points_[0], next[0]) +
                                   distanceSquared(points_[1], next[1]);
            const int32_t swapped = distanceSquared(points_[0], next[1]) +
                                    distanceSquared(points_[1], next[0]);
            const unsigned first = swapped < direct ? 1 : 0;
            points_[0] = next[first];
            points_[1] = next[1 - first];
            return;
        }

        // Reserve slots for continuing IDs before assigning newly landed fingers.
        TouchPoint slots[2];
        bool assigned[2] = {false, false};
        for (unsigned j = 0; j < 2; ++j) {
            if (!next[j].active) continue;
            for (unsigned i = 0; i < 2; ++i) {
                if (!slots[i].active && points_[i].active && points_[i].id == next[j].id) {
                    slots[i] = next[j];
                    assigned[j] = true;
                    break;
                }
            }
        }
        for (unsigned j = 0; j < 2; ++j)
            if (next[j].active && !assigned[j]) slots[slots[0].active ? 1 : 0] = next[j];
        points_[0] = slots[0];
        points_[1] = slots[1];
    }
};

} // namespace esjoy
