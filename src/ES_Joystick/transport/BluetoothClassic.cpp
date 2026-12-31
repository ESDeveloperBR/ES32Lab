#include "../core/Support.h"
#if ES32LAB_HAS_JOYSTICK

#include "Session.h"

namespace esjoy {
namespace detail {

bool Session::ownsChannel(uint16_t cid) {
    return cid && (cid == control.cid || cid == data.cid);
}

void Session::closeSession() {
    if (closing) return;
    closing = true;
#if ES_JOY_TONE && ES_JOY_PS4
    audioCongested = false;
#endif
    const uint16_t ctrl = control.cid, intr = data.cid;
    control = {};
    data = {};
    if (intr) L2CA_DisconnectReq(intr);
    if (ctrl) L2CA_DisconnectReq(ctrl);
    xQueueReset(queue);
#if ES_JOY_PS4_OUTPUTS
    rgbAllowed = false;
    clearOutputs();
#endif
    awaitingData = false;
    initiatedByPad = false;
    // Invalidate pending work before allowing a new device to claim the slot.
    hint = Model::AUTO;
    ++generation;
    ++revision;
    status = Phase::SEARCHING;
    closing = false;
}

void Session::onDisconnect(uint16_t cid, uint8_t respond) {
    if (trace) trace->printf("J%u Fechou cid=%u\n", player, cid);
    if (respond) L2CA_DisconnectRsp(cid);
    if (cid == data.cid)
        data = {};
    else if (cid == control.cid)
        control = {};
    else
        return;
    closeSession();
}

void Session::onChannelOpen(uint16_t cid, uint16_t result) {
    if (!ownsChannel(cid)) return;
    if (trace) trace->printf("J%u L2CAP cid=%u resultado=%u\n", player, cid, result);
    if (result) {
        onDisconnect(cid, 0);
        return;
    }
    Config cfg{};
    if (!L2CA_ConfigReq(cid, &cfg)) closeSession();
}

Session* findChannel(uint16_t cid) {
    for (auto& v : slots)
        if (v.ownsChannel(cid)) return &v;
    return nullptr;
}

Session* findDevice(const uint8_t* bda) {
    for (auto& v : slots)
        if (v.matchesAddress(bda)) return &v;
    return nullptr;
}

Session* freeSlot() {
    for (auto& v : slots)
        if (v.status == Phase::SEARCHING) return &v;
    return nullptr;
}

bool canScan() {
    if (paused || radio != Radio::READY || !freeSlot()) return false;
    for (auto& v : slots)
        if (v.status == Phase::CONNECTING) return false;
    return true;
}

void onIncoming(uint8_t* bda, uint16_t cid, uint16_t psm, uint8_t id) {
    auto* source = findDevice(bda);
    Session* v = nullptr;
    Model m = Model::AUTO;
    if (pairingDenied(bda, false)) {
        ++rejections;
        if (trace) trace->println("HID bloqueado");
        L2CA_ConnectRsp(bda, id, cid, 3, 0);
        return;
    }
    if (psm == kControlPsm && !source) {
        // Only the control channel may claim a free slot.
        m = knownModel(bda);
        if (isClassicEnabled(m)) v = freeSlot();
    } else if (psm == kInterruptPsm && source && source->status == Phase::CONNECTING &&
               source->control.cid && !source->data.cid) {
        // Both channels must belong to the same device.
        v = source;
    }
    if (!v || v->closing || !cid || findChannel(cid) || (psm == kControlPsm && !v->reserve())) {
        ++rejections;
        if (trace) trace->printf("HID recusado psm=%02X ocupado=%d\n", psm, !freeSlot());
        L2CA_ConnectRsp(bda, id, cid, 3, 0);
        return;
    }
    if (psm == kControlPsm) {
        v->selectDevice(bda, m);
        // Management runs on the sketch task. It may have finished while this
        // callback was waiting to claim its slot.
        if (pairingDenied(bda, false) || knownModel(bda) != m) {
            ++rejections;
            L2CA_ConnectRsp(bda, id, cid, 3, 0);
            v->closeSession();
            return;
        }
        v->initiatedByPad = true;
        v->control.cid = cid;
        if (discovering) esp_bt_gap_cancel_discovery();
    } else {
        v->awaitingData = false;
        v->data.cid = cid;
    }
    if (trace)
        trace->printf("J%u Entrada HID %s psm=%02X cid=%u\n", v->player, modelLabel(v->hint), psm,
                      cid);
    if (L2CA_ConnectRsp(bda, id, cid, 0, 0))
        v->onChannelOpen(cid, 0);
    else
        v->closeSession();
}

// Only one initiator opens the two channels at a time.
void Session::openData() {
    awaitingData = false;
    if (data.cid || control.ready != (kRx | kTx) || status != Phase::CONNECTING) return;
    if (trace) trace->println("Saida HID dados");
    data.cid = L2CA_ConnectReq(kInterruptPsm, address);
    if (!data.cid) closeSession();
}

// Deferred work carries a slot and generation so stale callbacks cannot close
// or update a later connection in the same slot.
constexpr unsigned kSlotBits = 2;
constexpr uintptr_t kSlotMask = (1u << kSlotBits) - 1;
constexpr uintptr_t kGenerationMask = UINTPTR_MAX >> kSlotBits;
static_assert(kSlots <= kSlotMask + 1, "Insufficient bits for the slot index");
void* makeToken(uint8_t player, uint32_t generation) {
    return reinterpret_cast<void*>((uintptr_t(generation) << kSlotBits) | (player - 1));
}
Session* sessionFromToken(void* token) {
    const uintptr_t t = uintptr_t(token);
    const auto i = t & kSlotMask;
    if (i >= kSlots || (slots[i].generation.load() & kGenerationMask) != (t >> kSlotBits))
        return nullptr;
    return &slots[i];
}

void completeData(void* token) {
    auto* v = sessionFromToken(token);
    if (v && v->awaitingData) v->openData();
}
// The channel may have opened while this callback was queued.
// An expired connection attempt must never close a ready session.
void expireOpening(void* token) {
    auto* v = sessionFromToken(token);
    if (!v || v->status != Phase::CONNECTING) return;
    if (trace) trace->printf("J%u tempo de abertura esgotado\n", v->player);
    v->closeSession();
}
void expireSession(void* token) {
    auto* v = sessionFromToken(token);
    if (!v || (v->status != Phase::CONNECTING && v->status != Phase::CONNECTED)) return;
    if (trace) trace->printf("J%u encerrando sessao\n", v->player);
#if ES_JOY_PS4_OUTPUTS && (ES_JOY_VIBRATION || ES_JOY_TONE || ES_JOY_MICROPHONE)
    v->stopBeforeClose();
#endif
    v->closeSession();
}

void Session::markReady(uint16_t cid, uint8_t part) {
    if (!ownsChannel(cid)) return;
    Channel& channel = cid == control.cid ? control : data;
    channel.ready |= part;
    if (control.ready != (kRx | kTx)) return;
    if (!data.cid) {
        // On reconnection the Mini and PS4 can initiate both channels.
        // Wait before opening the interrupt channel locally to avoid
        // simultaneous requests from both ends.
        if (initiatedByPad)
            awaitingData = true;
        else
            openData();
    } else if (data.ready == (kRx | kTx)) {
        awaitingData = false;
#if ES_JOY_PS4_OUTPUTS
        rgbAllowed = hint == Model::PS4;
#endif
        status = Phase::CONNECTED;
    }
}

void Session::onConfigRequest(uint16_t cid, Config*) {
    if (!ownsChannel(cid)) return;
    Config response{};
    if (L2CA_ConfigRsp(cid, &response))
        markReady(cid, kRx);
    else
        closeSession();
}

void Session::onConfigConfirm(uint16_t cid, Config* cfg) {
    if (!ownsChannel(cid)) return;
    if (cfg && cfg->result == 0)
        markReady(cid, kTx);
    else
        closeSession();
}

void Session::receive(uint16_t cid, Header* pkt) {
    if (!pkt) return;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(pkt + 1) + pkt->offset;
    Packet packet{};
    if (cid == data.cid && pkt->length >= 2 && p[0] == 0xA1) {
        const size_t length = pkt->length - 1u;
        packet.session = generation.load();
#if ES_JOY_MICROPHONE && ES_JOY_PS4
        if (hint == Model::PS4 && length >= 3 && p[1] >= 0x11 && p[1] <= 0x19 &&
            (p[3] & 0x80) && (length != 78 || !(p[2] & 0x80))) {
            // Never enqueue audio. Keep the full input prefix of a mixed packet.
            if (length <= 547 && receiveAudio(p, pkt->length) && (p[2] & 0x80) && length >= 85) {
                packet.length = sizeof(packet.bytes);
                memcpy(packet.bytes, p + 1, packet.length);
                packet.bytes[0] = 0x11;
            }
        } else
#endif
        if (length <= sizeof(packet.bytes)) {
            packet.length = length;
            memcpy(packet.bytes, p + 1, length);
        }
        if (packet.length) enqueueReport(queue, packet, peak, drops);
    }
    if (trace && cid == control.cid && pkt->length)
        trace->printf("Controle HID tipo=%02X bytes=%u\n", p[0], pkt->length);
    osi_free_func(pkt);
}

void onChannelOpen(uint16_t cid, uint16_t r) {
    if (auto* v = findChannel(cid)) v->onChannelOpen(cid, r);
}
void onConfigRequest(uint16_t cid, Config* cfg) {
    if (auto* v = findChannel(cid)) v->onConfigRequest(cid, cfg);
}
void onConfigConfirm(uint16_t cid, Config* cfg) {
    if (auto* v = findChannel(cid)) v->onConfigConfirm(cid, cfg);
}
void onDisconnect(uint16_t cid, bool respond) {
    if (auto* v = findChannel(cid))
        v->onDisconnect(cid, respond);
    else if (respond)
        L2CA_DisconnectRsp(cid);
}
void receive(uint16_t cid, Header* pkt) {
    if (auto* v = findChannel(cid))
        v->receive(cid, pkt);
    else if (pkt)
        osi_free_func(pkt);
}

#if ES_JOY_TONE && ES_JOY_PS4
// Bluedroid reports both edges on its own task. A congested write can
// already have drained by the time the audio worker reads its result.
void onCongestion(uint16_t cid, bool blocked) {
    auto* slot = findChannel(cid);
    if (slot && slot->data.cid == cid && !slot->closing && slot->hint == Model::PS4)
        slot->audioCongested = blocked;
}
#endif

void registerClassic(void*) {
    static Callbacks cb = {onIncoming,
                           onChannelOpen,
                           nullptr,
                           onConfigRequest,
                           onConfigConfirm,
                           onDisconnect,
                           [](uint16_t, uint16_t) {},
                           [](uint8_t*) {},
                           receive,
                           nullptr,
                           nullptr};
    auto* interrupt = &cb;
#if ES_JOY_TONE && ES_JOY_PS4
    static Callbacks dataCallbacks = cb;
    dataCallbacks.congestion = onCongestion;
    interrupt = &dataCallbacks;
#endif
    if (!L2CA_Register(kControlPsm, &cb) || !L2CA_Register(kInterruptPsm, interrupt)) {
        radio = Radio::ERROR;
        return;
    }
    // Use authentication and encryption on both channels.
    for (uint8_t source = 0; source < 2; ++source) {
        uint16_t level = source ? 0x30 : 0x06;
        if (!BTM_SetSecurityLevel(source, "HID Control", 32, level, kControlPsm, 0, 0) ||
            !BTM_SetSecurityLevel(source, "HID Input", 34, level, kInterruptPsm, 0, 0)) {
            radio = Radio::ERROR;
            return;
        }
    }
    int known = 0;
    for (int i = 0; i < bondCount; ++i) {
        const auto m = knownModel(bonds[i]);
        if (m != Model::AUTO) ++known;
    }
    if (trace) trace->printf("Perfis ja conhecidos: %d de %d\n", known, bondCount);
    radio = Radio::READY;
}

void connectCandidate(void*) {
    if (outgoing != Request::SCHEDULED) return;
    auto* v = freeSlot();
    if (!v || !canScan() || candidateRevision != revision.load() || findDevice(candidate) ||
        pairingDenied(candidate, false) ||
        !v->reserve()) {
        outgoing = Request::NONE;
        return;
    }
    v->selectDevice(candidate, candidateHint);
    const bool stale = candidateRevision + 1u != revision.load() ||
                       pairingDenied(candidate, false);
    outgoing = Request::NONE;
    if (stale) {
        v->closeSession();
        return;
    }
    v->initiatedByPad = false;
    if (trace) trace->printf("J%u Saida HID apos descoberta\n", v->player);
    v->control.cid = L2CA_ConnectReq(kControlPsm, v->address);
    if (!v->control.cid) v->closeSession();
}

void onGap(esp_bt_gap_cb_event_t e, esp_bt_gap_cb_param_t* p) {
    if (e == ESP_BT_GAP_REMOVE_BOND_DEV_COMPLETE_EVT) {
        const auto& result = p->remove_bond_dev_cmpl;
        bondRemoved(result.bda, false, result.status == ESP_BT_STATUS_SUCCESS);
    } else if (e == ESP_BT_GAP_DISC_STATE_CHANGED_EVT) {
        discovering = p->disc_st_chg.state == ESP_BT_GAP_DISCOVERY_STARTED;
        if (discovering && (discardInquiry || !canScan())) esp_bt_gap_cancel_discovery();
    } else if (e == ESP_BT_GAP_DISC_RES_EVT && !discardInquiry && canScan() &&
               outgoing == Request::NONE) {
        auto& response = p->disc_res;
        if (findDevice(response.bda) || pairingDenied(response.bda, false)) return;
        uint32_t cod = 0;
        for (int i = 0; i < response.num_prop; ++i) {
            const auto& c = response.prop[i];
            if (c.type == ESP_BT_GAP_DEV_PROP_COD && c.len >= 4) memcpy(&cod, c.val, 4);
        }
        for (int i = 0; i < response.num_prop; ++i) {
            const auto& field = response.prop[i];
            const uint8_t* name = nullptr;
            uint8_t n = 0;
            if (field.type == ESP_BT_GAP_DEV_PROP_BDNAME) {
                name = static_cast<uint8_t*>(field.val);
                n = field.len;
            } else if (field.type == ESP_BT_GAP_DEV_PROP_EIR) {
                name = esp_bt_gap_resolve_eir_data(static_cast<uint8_t*>(field.val),
                                                   ESP_BT_EIR_TYPE_CMPL_LOCAL_NAME, &n);
                if (!name || !n)
                    name = esp_bt_gap_resolve_eir_data(static_cast<uint8_t*>(field.val),
                                                       ESP_BT_EIR_TYPE_SHORT_LOCAL_NAME, &n);
            }
            if (!name || !n) continue;
            size_t size = strnlen(reinterpret_cast<const char*>(name), n);
            const auto m = modelByName(reinterpret_cast<const char*>(name), size);
            const bool target = isClassicEnabled(m);
            if (trace && target)
                trace->printf("BT %.*s (classe %06X)\n", int(size), name, unsigned(cod));
            if (target) {
                candidateRevision = revision.load();
                candidateHint = m;
                memcpy(candidate, response.bda, sizeof(candidate));
                outgoing = Request::SEEN;
                if (discovering) esp_bt_gap_cancel_discovery();
                return;
            }
        }
    } else if (e == ESP_BT_GAP_AUTH_CMPL_EVT && findDevice(p->auth_cmpl.bda)) {
        if (trace) trace->printf("Autenticacao status=%d\n", p->auth_cmpl.stat);
    } else if (e == ESP_BT_GAP_CFM_REQ_EVT) {
        esp_bt_gap_ssp_confirm_reply(p->cfm_req.bda, findDevice(p->cfm_req.bda) &&
                                     !pairingDenied(p->cfm_req.bda, false));
    } else if (e == ESP_BT_GAP_PIN_REQ_EVT) {
        esp_bt_pin_code_t pin = {'0', '0', '0', '0'};
        esp_bt_gap_pin_reply(p->pin_req.bda, findDevice(p->pin_req.bda) && !p->pin_req.min_16_digit &&
                             !pairingDenied(p->pin_req.bda, false),
                             4, pin);
    }
}

} // namespace detail
} // namespace esjoy

#endif // ES32LAB_HAS_JOYSTICK
