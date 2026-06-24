#include "readers/ICardReader.h"

namespace ace {

std::string_view to_string(ReaderModel m) noexcept {
    switch (m) {
        case ReaderModel::SanwaCRP1231BR10:  return "Sanwa CRP-1231BR-10";
        case ReaderModel::SanwaCRP1231LRNAB: return "Sanwa CRP-1231LR-10NAB";
        case ReaderModel::SanwaCRS31R10HS3:  return "Sanwa CR-S31R-10HS3";
        case ReaderModel::SaxaHW210:         return "Saxa HW210";
        case ReaderModel::Generic:           return "Generic RS232";
        case ReaderModel::Virtual:           return "Virtual Reader";
    }
    return "Unknown";
}

std::optional<ReaderModel> parse_reader_model(std::string_view s) noexcept {
    if (s == "sanwa_crp1231br10")  return ReaderModel::SanwaCRP1231BR10;
    if (s == "sanwa_crp1231lrnab") return ReaderModel::SanwaCRP1231LRNAB;
    if (s == "sanwa_crs31r10hs3")  return ReaderModel::SanwaCRS31R10HS3;
    if (s == "saxa_hw210")         return ReaderModel::SaxaHW210;
    if (s == "generic")            return ReaderModel::Generic;
    if (s == "virtual")            return ReaderModel::Virtual;
    return std::nullopt; // "auto" or unknown
}

SerialParams default_params_for(ReaderModel m) noexcept {
    switch (m) {
        case ReaderModel::SanwaCRP1231BR10:
            return {9600, 8, 1, Parity::Even};   // SEGA NAOMI/Triforce/Hikaru
        case ReaderModel::SanwaCRP1231LRNAB:
            return {9600, 8, 1, Parity::None};    // Wangan MT 1-2, MKGP, iDOLM@STER
        case ReaderModel::SanwaCRS31R10HS3:
            return {38400, 8, 1, Parity::Even};   // Wangan MT 3 / 3DX / 3DX+
        case ReaderModel::SaxaHW210:
            return {9600, 8, 1, Parity::Even};    // provisional (community research)
        case ReaderModel::Generic:
            return {9600, 8, 1, Parity::None};    // safe RS232 default; user overrides
        case ReaderModel::Virtual:
            return {9600, 8, 1, Parity::None};    // irrelevant for software loopback
    }
    return {9600, 8, 1, Parity::None};
}

std::string_view to_string(ReaderState s) noexcept {
    switch (s) {
        case ReaderState::Disconnected: return "DISCONNECTED";
        case ReaderState::Idle:         return "IDLE";
        case ReaderState::Ready:        return "READY";
        case ReaderState::CardInserted: return "CARD_INSERTED";
        case ReaderState::Reading:      return "READING";
        case ReaderState::Writing:      return "WRITING";
        case ReaderState::CardEjected:  return "CARD_EJECTED";
        case ReaderState::Error:        return "ERROR";
    }
    return "UNKNOWN";
}

} // namespace ace
