#include "Connect.h"

Connect::Z1FixContext Connect::z1FixContext() {
    Z1FixContext context;
    context.network = getConfig().getNetworkID();
    context.boiler = getConfig().boilerId();
    context.connect = getIdAssociation();
    return context;
}

bool Connect::rememberZ1FixFirmware(const byte* response) {
    FrisquetRadio::RadioTrameHeader header;
    memcpy(&header, response, sizeof(header));
    BoilerFirmware version;
    if (header.idAssociation != getIdAssociation()
        || !version.decode(response + sizeof(header) + 1, 4)) return false;
    _z1FixFirmwareContext = z1FixContext();
    _z1FixFirmware = version;
    return true;
}

Connect::Z1FixStatus Connect::z1FixStatus(bool accessoriesPaired) {
#if !defined(WIFI_LoRa_32_V3)
    return Z1FixStatus::Board;
#endif
    if (!getConfig().useConnect() || getConfig().useConnectPassive()) return Z1FixStatus::ConnectMode;
    if (!estAssocie() || getConfig().getNetworkID().isBroadcast()) return Z1FixStatus::ConnectPairing;
    if (!getConfig().boilerIdKnown() || getConfig().boilerId() != 0x80) return Z1FixStatus::Boiler;
    if (!accessoriesPaired || !getConfig().useZone1() || !getConfig().useSatelliteZ1()
        || !getConfig().useSatelliteVirtualZ1() || !getConfig().useSondeExterieure())
        return Z1FixStatus::Accessories;
    if (!_z1FixFirmware.known || !(_z1FixFirmwareContext == _z1FixContext))
        return Z1FixStatus::FirmwareUnknown;
    if (_z1FixFirmware.major != 19 || _z1FixFirmware.minor != 2 || _z1FixFirmware.build != 109)
        return Z1FixStatus::FirmwareOther;
    return Z1FixStatus::Active;
}

void Connect::updateZ1Fix(uint8_t associationSatellite, uint8_t associationSonde) {
    const Z1FixContext context = z1FixContext();
    const bool contextChanged = !(context == _z1FixContext);
    const bool accessoriesChanged = _z1FixSatellite != associationSatellite || _z1FixSonde != associationSonde;
    if (contextChanged && _z1FixStatus != Z1FixStatus::Initial && !_initialReadPending) {
        _z1FixFirmware = {};
        // Une autre chaudière ou association mérite sa propre vérification.
        _z1FixFirmwareCheckedMs = millis() - Z1Fix::firmwareRetryMs;
    }
    _z1FixContext = context;
    _z1FixSatellite = associationSatellite;
    _z1FixSonde = associationSonde;

    const Z1FixStatus status = z1FixStatus(associationSatellite != 0xFF && associationSonde != 0xFF);
    if (status != _z1FixStatus || contextChanged || accessoriesChanged) {
        abandonZ1Fix("contexte modifié");
        _z1FixDeparture = {};
        _z1FixDepartureAttempt = 0;
        _z1FixCdc = {};
        _z1FixCdcAttempt = 0;
        _z1FixEnabledMs = millis();
        _z1FixLastClock = 0;
        const char* reason = "";
        switch (status) {
            case Z1FixStatus::Board: reason = "carte différente de la Heltec V3"; break;
            case Z1FixStatus::ConnectMode: reason = "Connect virtuel actif requis"; break;
            case Z1FixStatus::ConnectPairing: reason = "Connect ou réseau non associé"; break;
            case Z1FixStatus::Boiler: reason = "chaudière 0x80 non confirmée"; break;
            case Z1FixStatus::Accessories: reason = "satellite virtuel Z1 et sonde associés requis"; break;
            case Z1FixStatus::FirmwareUnknown: reason = "firmware chaudière inconnu ou en attente"; break;
            case Z1FixStatus::FirmwareOther: reason = "firmware chaudière différent de 19.02.0109"; break;
            case Z1FixStatus::Active: reason = "firmware 19.02.0109 et contexte validé"; break;
            case Z1FixStatus::Initial: break;
        }
        info("[Z1FIX] %s : %s.", status == Z1FixStatus::Active ? "actif" : "inactif", reason);
    }
    _z1FixStatus = status;
    if (status == Z1FixStatus::Active) {
        updateZ1FixClock();
        reportZ1FixAge(_z1FixDeparture, "Départ Z1");
        reportZ1FixAge(_z1FixCdc, "CDC");
    }
}

void Connect::updateZ1FixClock() {
    if (timeStatus() == timeNotSet) return;
    const uint32_t seconds = ::now();
    if (seconds < _z1FixLastClock && _z1FixLastClock - seconds >= Z1Fix::clockRewindSeconds) {
        abandonZ1Fix("abandonné, heure chaudière corrigée vers le passé");
        _readZ1FixLate = false;
        // Ignorer la minute où l'heure a changé. Les valeurs et leur âge restent
        // valides dans le temps monotone, même si les prochains créneaux sont antérieurs.
        _z1FixDeparture.lastSlot = _z1FixCdc.lastSlot = Z1Fix::slot(seconds);
        _z1FixDepartureAttempt = _z1FixCdcAttempt = 0;
        info("[Z1FIX] Heure chaudière corrigée vers le passé de %lu s. Reprise aux prochains créneaux.",
             static_cast<unsigned long>(_z1FixLastClock - seconds));
    }
    _z1FixLastClock = seconds;
}

void Connect::reportZ1FixAge(Z1Fix::Sample& sample, const char* name) {
    const uint32_t uptime = millis();
    if (!sample.stale(uptime, _z1FixEnabledMs)) return;
    const auto age = (uptime - (sample.hasValue ? sample.updatedMs : _z1FixEnabledMs)) / 60000UL;
    info("[Z1FIX] %s : aucune mesure Z1FIX récente depuis %lu min (%s).", name, age,
         sample.hasValue ? "dernière mesure Z1FIX conservée" : "source officielle en attente du premier relevé Z1FIX");
}

bool Connect::z1FixCommandePrioritaire(bool commandeSatellite) {
    return commandeSatellite || _modeEcsCommandPending
        || _zone1.enAttente() || _zone2.enAttente() || _zone3.enAttente();
}

void Connect::diagnoseZ1Fix(uint16_t address, uint32_t slot, const temperature16* value, const char* reason) {
    if (!getConfig().developerMode()) return;
    const unsigned minute = (slot / 60) % 60;
    const unsigned hour = (slot / 3600) % 24;
    if (value) {
        debug("[Z1FIX] %02u:%02u 0x%04X brut=0x%02X%02X température=%.1f °C : %s.",
              hour, minute, address, value->bytes[0], value->bytes[1], value->toFloat(), reason);
    } else {
        debug("[Z1FIX] %02u:%02u 0x%04X : %s.", hour, minute, address, reason);
    }
}

bool Connect::applyZ1FixDeparture(uint16_t address, uint32_t slot, const temperature16& value) {
    if (!_z1FixDeparture.accept(slot, millis(), Z1Fix::departureIntervalMs)) {
        diagnoseZ1Fix(address, slot, &value, "rejeté, créneau ancien, répété ou trop proche");
        return false;
    }
    getZone1().setTemperatureDepart(value.toFloat());
    diagnoseZ1Fix(address, slot, &value, "accepté");
    return true;
}

void Connect::applyZ1FixCdc(uint32_t slot, const temperature16& value) {
    if (!_z1FixCdc.accept(slot, millis(), Z1Fix::cdcIntervalMs)) {
        diagnoseZ1Fix(Z1Fix::cdcDirect, slot, &value, "rejeté, créneau ancien, répété ou trop proche");
        return;
    }
    setTemperatureCDC(value.toFloat());
    diagnoseZ1Fix(Z1Fix::cdcDirect, slot, &value, "accepté");
    publishMqtt();
}

void Connect::abandonZ1Fix(const char* reason) {
    if (!_z1FixReadAddress) return;
    diagnoseZ1Fix(_z1FixReadAddress, _z1FixReadSlot, nullptr, reason);
    if (radio().operationGeneration() == _z1FixGeneration) radio().yieldRead(getId());
    _z1FixReadAddress = 0;
}

void Connect::pollZ1Fix(bool commandeSatellite) {
    if (!_z1FixReadAddress) return;
    if (radio().operationGeneration() != _z1FixGeneration || z1FixCommandePrioritaire(commandeSatellite)
        || radio().hasBufferedPacket() || (radio().readGuarding(getId()) && radio().hasPendingPacket())
        || timeStatus() == timeNotSet
        || !Z1Fix::withinSlot(RadioSchedule::clockSeconds(), _z1FixReadSlot)) {
        abandonZ1Fix("abandonné, priorité radio, contexte ou fin de créneau");
        return;
    }
    radio().pollRead();
    if (!radio().readReady(getId())) return;
    const uint16_t address = _z1FixReadAddress;
    _z1FixReadAddress = 0;
    byte data[RADIOLIB_SX126X_MAX_PACKET_LENGTH];
    size_t length = sizeof(data);
    const int16_t result = radio().takeRead(getId(), data, length);
    const size_t prefix = sizeof(FrisquetRadio::RadioTrameHeader) + 1;
    const size_t payload = address == Z1Fix::firmwareAddress ? 4 : 2;
    FrisquetRadio::RadioTrameHeader header;
    if (result != RADIOLIB_ERR_NONE || length != prefix + payload || data[prefix - 1] != payload) {
        diagnoseZ1Fix(address, _z1FixReadSlot, nullptr, "rejeté, réponse absente ou invalide");
        return;
    }
    memcpy(&header, data, sizeof(header));
    if (header.idAssociation != getIdAssociation()) {
        diagnoseZ1Fix(address, _z1FixReadSlot, nullptr, "rejeté, association différente");
        return;
    }
    if (address == Z1Fix::firmwareAddress) {
        if (!rememberZ1FixFirmware(data))
            diagnoseZ1Fix(address, _z1FixReadSlot, nullptr, "rejeté, version BCD invalide");
        return;
    }
    const temperature16 value(data[prefix], data[prefix + 1]);
    if (address == Z1Fix::cdcDirect) applyZ1FixCdc(_z1FixReadSlot, value);
    else if (applyZ1FixDeparture(address, _z1FixReadSlot, value)) _zone1.publishMqtt();
}

void Connect::startZ1Fix(bool commandeSatellite) {
    const uint32_t uptime = millis();
    const bool refresh = _z1FixStatus == Z1FixStatus::FirmwareUnknown
        && uptime - _z1FixFirmwareCheckedMs >= Z1Fix::firmwareRetryMs;
    if ((_z1FixStatus != Z1FixStatus::Active && !refresh) || _initialReadPending
        || _readKind != ReadKind::None || _z1FixReadAddress || radio().busy()
        || z1FixCommandePrioritaire(commandeSatellite) || radio().hasPendingPacket()
        || timeStatus() == timeNotSet) return;

    const uint32_t seconds = RadioSchedule::clockSeconds();
    const uint32_t slot = Z1Fix::slot(seconds);
    const uint16_t departure = Z1Fix::departureAddress(seconds);
    const bool cdcOnly = (seconds / 60) % 10 == 6;
    if ((!departure && !cdcOnly) || seconds % 60 < Z1Fix::firstSecond
        || seconds % 60 >= Z1Fix::startDeadline || RadioSchedule::quietWindow(seconds)) return;

    uint16_t address = 0;
    if (refresh) address = Z1Fix::firmwareAddress;
    else if (departure && slot > _z1FixDepartureAttempt
             && _z1FixDeparture.canAccept(slot, uptime, Z1Fix::departureIntervalMs)) address = departure;
    else if (slot > _z1FixCdcAttempt
             && _z1FixCdc.canAccept(slot, uptime, Z1Fix::cdcIntervalMs)) address = Z1Fix::cdcDirect;
    else return;
    FrisquetRadio::RadioTrameHeader request;
    request.idExpediteur = getId();
    request.idDestinataire = getConfig().boilerId();
    request.idAssociation = getIdAssociation();
    request.idMessage = incrementIdMessage();
    request.idReception = 1;
    if (!radio().beginRead(getId(), request, address, refresh ? 2 : 1, 1)) return;
    if (refresh) {
        _z1FixFirmwareCheckedMs = uptime;
        info("[Z1FIX] Nouvelle tentative de lecture du firmware chaudière (0x7541).");
    }
    else if (address == Z1Fix::cdcDirect) _z1FixCdcAttempt = slot;
    else _z1FixDepartureAttempt = slot;
    _z1FixReadAddress = address;
    _z1FixReadSlot = slot;
    _z1FixGeneration = radio().operationGeneration();
}
