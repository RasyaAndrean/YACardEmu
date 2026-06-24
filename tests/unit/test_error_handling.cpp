#include <catch2/catch_test_macros.hpp>

#include "core/Error.h"

using namespace ace;

TEST_CASE("every error code has a stable id", "[error]") {
    REQUIRE(code_id(ErrorCode::SerialPortNotFound) == "ERR_SERIAL_PORT_NOT_FOUND");
    REQUIRE(code_id(ErrorCode::ConfigParseError) == "ERR_CONFIG_PARSE_ERROR");
    REQUIRE(code_id(ErrorCode::Ok) == "OK");
}

TEST_CASE("make_error fills actionable defaults", "[error]") {
    auto e = make_error(ErrorCode::SerialPortNotFound, "no port");
    REQUIRE(e.code == ErrorCode::SerialPortNotFound);
    REQUIRE(e.severity == Severity::Warn);
    REQUIRE_FALSE(e.suggestion.empty());          // actionable
    REQUIRE(e.doc_url.find("err-serial-port-not-found") != std::string::npos);
}

TEST_CASE("fatal config errors are marked fatal", "[error]") {
    auto e = make_error(ErrorCode::ConfigValidationError, "bad field");
    REQUIRE(e.severity == Severity::Fatal);
}

TEST_CASE("summary is id + message", "[error]") {
    auto e = make_error(ErrorCode::ReaderTimeout, "no response");
    REQUIRE(e.summary() == "ERR_READER_TIMEOUT: no response");
}

TEST_CASE("AceException carries its info", "[error]") {
    try {
        throw AceException(make_error(ErrorCode::WebServerBindFailed, "port busy"));
    } catch (const AceException& e) {
        REQUIRE(e.info().code == ErrorCode::WebServerBindFailed);
        REQUIRE(std::string(e.what()).find("ERR_WEB_SERVER_BIND_FAILED") != std::string::npos);
    }
}
