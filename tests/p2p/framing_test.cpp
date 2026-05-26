#include <catch2/catch_test_macros.hpp>
#include <p2p/framing.h>
#include <cstring>

using namespace p2p;

// Basic encode/decode
TEST_CASE("Levin frame encode/decode round-trip", "[p2p][framing]")
{
  SECTION("Request frame with payload")
  {
    uint32_t command = 1001;
    std::vector<uint8_t> payload = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10};

    auto frame = encode_frame(command, payload, false, kLevinOk);

    auto result = decode_frame_header(frame);
    REQUIRE(result.has_value());

    auto [header, offset] = result.value();
    REQUIRE(header.signature == kLevinSignature);
    REQUIRE(header.payload_size == payload.size());
    REQUIRE(header.command == command);
    REQUIRE(header.flags == kLevinRequest);
    REQUIRE(header.return_code == kLevinOk);
    REQUIRE(header.protocol_version == kLevinVersion);

    // Payload follows header
    auto payload_span = std::span<const uint8_t>(frame).subspan(offset);
    REQUIRE(payload_span.size() == payload.size());
    REQUIRE(std::memcmp(payload_span.data(), payload.data(), payload.size()) == 0);
  }

  SECTION("Response frame")
  {
    uint32_t command = 2004;
    std::vector<uint8_t> payload = {0xAA, 0xBB, 0xCC};

    auto frame = encode_frame(command, payload, true, 0);

    auto result = decode_frame_header(frame);
    REQUIRE(result.has_value());

    auto [header, offset] = result.value();
    REQUIRE(header.signature == kLevinSignature);
    REQUIRE(header.payload_size == 3);
    REQUIRE(header.command == command);
    REQUIRE(header.flags == kLevinResponse);
    REQUIRE(header.return_code == 0);
  }

  SECTION("Empty payload")
  {
    std::vector<uint8_t> empty_payload;
    auto frame = encode_frame(2001, empty_payload, false, kLevinOk);

    auto result = decode_frame_header(frame);
    REQUIRE(result.has_value());

    auto [header, offset] = result.value();
    REQUIRE(header.payload_size == 0);
    REQUIRE(offset + header.payload_size == frame.size());
  }

  SECTION("Non-zero return code")
  {
    std::vector<uint8_t> empty;
    auto frame = encode_frame(1001, empty, true, -5);

    auto result = decode_frame_header(frame);
    REQUIRE(result.has_value());
    REQUIRE(result.value().first.return_code == -5);
  }
}

// Request/response has_response field
TEST_CASE("has_response flag", "[p2p][framing]")
{
  SECTION("Request has_response = 1")
  {
    std::vector<uint8_t> payload = {0x01};
    auto frame = encode_frame(1001, payload, false, kLevinOk);
    auto result = decode_frame_header(frame);
    REQUIRE(result.has_value());
    // has_response=1 means "this is a request, please respond"
    REQUIRE(result.value().first.has_response == 1);
  }

  SECTION("Response has_response = 0")
  {
    std::vector<uint8_t> payload = {0x01};
    auto frame = encode_frame(1001, payload, true, kLevinOk);
    auto result = decode_frame_header(frame);
    REQUIRE(result.has_value());
    REQUIRE(result.value().first.has_response == 0);
  }
}

// Validation
TEST_CASE("Frame validation rejects bad data", "[p2p][framing]")
{
  SECTION("Too short")
  {
    std::vector<uint8_t> data = {0x01, 0x02, 0x03};
    auto result = decode_frame_header(data);
    REQUIRE(!result.has_value());
  }

  SECTION("Empty")
  {
    std::vector<uint8_t> empty;
    auto result = decode_frame_header(empty);
    REQUIRE(!result.has_value());
  }

  SECTION("Bad signature")
  {
    FrameHeader bad{};
    bad.signature = 0xDEADBEEFCAFE1234ULL;
    bad.payload_size = 10;
    bad.command = 1001;
    bad.flags = kLevinRequest;
    bad.protocol_version = kLevinVersion;

    std::vector<uint8_t> data(sizeof(FrameHeader));
    std::memcpy(data.data(), &bad, sizeof(FrameHeader));

    auto result = decode_frame_header(data);
    REQUIRE(!result.has_value());
  }

  SECTION("Payload exceeds max")
  {
    std::vector<uint8_t> data(sizeof(FrameHeader));
    auto *header = reinterpret_cast<FrameHeader *>(data.data());
    header->signature = kLevinSignature;
    header->payload_size = kLevinMaxPayload + 1;
    header->command = 1001;
    header->flags = kLevinRequest;
    header->protocol_version = kLevinVersion;

    auto result = decode_frame_header(data);
    REQUIRE(!result.has_value());
  }

  SECTION("Max payload exactly is accepted")
  {
    std::vector<uint8_t> data(sizeof(FrameHeader));
    auto *header = reinterpret_cast<FrameHeader *>(data.data());
    header->signature = kLevinSignature;
    header->payload_size = kLevinMaxPayload;
    header->command = 1001;
    header->flags = kLevinRequest;
    header->protocol_version = kLevinVersion;

    auto result = decode_frame_header(data);
    REQUIRE(result.has_value());
    REQUIRE(result.value().first.payload_size == kLevinMaxPayload);
  }
}

// Size and determinism
TEST_CASE("Frame size and determinism", "[p2p][framing]")
{
  SECTION("Total size equals header plus payload")
  {
    std::vector<uint8_t> payload(1024, 0x42);
    auto frame = encode_frame(2006, payload, false, kLevinOk);
    REQUIRE(frame.size() == sizeof(FrameHeader) + 1024);
  }

  SECTION("Same inputs produce same output")
  {
    std::vector<uint8_t> payload = {0x01, 0x02, 0x03, 0x04};
    auto frame1 = encode_frame(1001, payload, false, kLevinOk);
    auto frame2 = encode_frame(1001, payload, false, kLevinOk);
    REQUIRE(frame1 == frame2);
  }
}

// All command IDs
TEST_CASE("All P2P command IDs survive framing", "[p2p][framing]")
{
  std::vector<uint32_t> commands = {
      1001, 1002, 1003,
      2001, 2002, 2003, 2004, 2006, 2007, 2008, 2009, 2010, 2011, 2012};

  for (auto cmd : commands)
  {
    std::vector<uint8_t> payload = {0x42};
    auto frame = encode_frame(cmd, payload, false, kLevinOk);

    auto result = decode_frame_header(frame);
    REQUIRE(result.has_value());
    REQUIRE(result.value().first.command == cmd);
  }
}