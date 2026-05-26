#include <catch2/catch_test_macros.hpp>
#include <serialization/transaction_types.h>
#include <serialization/transaction_serialize.h>
#include <serialization/raw_binary.h>
#include <serialization/binary_stream.h>
#include <cstring>

using namespace cn;
using namespace serialization;

// Helpers
static auto make_hash(uint8_t seed) -> crypto::Hash
{
  crypto::Hash h{};
  h.fill(seed);
  return h;
}

static auto make_key_image(uint8_t seed) -> crypto::KeyImage
{
  crypto::KeyImage ki{};
  ki.fill(seed);
  return ki;
}

static auto make_public_key(uint8_t seed) -> crypto::PublicKey
{
  crypto::PublicKey pk{};
  pk.fill(seed);
  return pk;
}

static auto make_signature(uint8_t seed) -> crypto::Signature
{
  crypto::Signature sig{};
  sig.c.fill(seed);
  sig.r.fill(static_cast<uint8_t>(seed + 1));
  return sig;
}

static auto signatures_equal(const crypto::Signature &a, const crypto::Signature &b) -> bool
{
  return a.c == b.c && a.r == b.r;
}

// BaseInput
TEST_CASE("BaseInput round-trip", "[serialization][transaction]")
{
  BaseInput original{};
  original.block_index = 12345;

  TransactionInput var = original;
  auto blob = to_raw_binary(var);
  auto restored = from_raw_binary<TransactionInput>(blob);

  REQUIRE(std::holds_alternative<BaseInput>(restored));
  REQUIRE(std::get<BaseInput>(restored).block_index == 12345);
}

// KeyInput
TEST_CASE("KeyInput round-trip", "[serialization][transaction]")
{
  SECTION("Basic")
  {
    KeyInput original{};
    original.amount = 1000000;
    original.output_indexes = {0, 1, 5, 10};
    original.key_image = make_key_image(0x42);

    TransactionInput var = original;
    auto blob = to_raw_binary(var);
    auto restored = from_raw_binary<TransactionInput>(blob);

    REQUIRE(std::holds_alternative<KeyInput>(restored));
    const auto &ki = std::get<KeyInput>(restored);
    REQUIRE(ki.amount == 1000000);
    REQUIRE(ki.output_indexes.size() == 4);
    REQUIRE(ki.output_indexes[0] == 0);
    REQUIRE(ki.output_indexes[3] == 10);
    REQUIRE(ki.key_image == make_key_image(0x42));
  }

  SECTION("Empty output indexes")
  {
    KeyInput original{};
    original.amount = 500;
    original.output_indexes = {};

    TransactionInput var = original;
    auto blob = to_raw_binary(var);
    auto restored = from_raw_binary<TransactionInput>(blob);

    REQUIRE(std::holds_alternative<KeyInput>(restored));
    REQUIRE(std::get<KeyInput>(restored).output_indexes.empty());
  }
}

// MultisignatureInput
TEST_CASE("MultisignatureInput round-trip", "[serialization][transaction]")
{
  MultisignatureInput original{};
  original.amount = 5000000;
  original.signature_count = 3;
  original.output_index = 7;
  original.term = 100;

  TransactionInput var = original;
  auto blob = to_raw_binary(var);
  auto restored = from_raw_binary<TransactionInput>(blob);

  REQUIRE(std::holds_alternative<MultisignatureInput>(restored));
  const auto &ms = std::get<MultisignatureInput>(restored);
  REQUIRE(ms.amount == 5000000);
  REQUIRE(ms.signature_count == 3);
  REQUIRE(ms.output_index == 7);
  REQUIRE(ms.term == 100);
}

// KeyOutput
TEST_CASE("KeyOutput round-trip", "[serialization][transaction]")
{
  KeyOutput original{};
  original.key = make_public_key(0xAA);

  TransactionOutputTarget var = original;
  auto blob = to_raw_binary(var);
  auto restored = from_raw_binary<TransactionOutputTarget>(blob);

  REQUIRE(std::holds_alternative<KeyOutput>(restored));
  REQUIRE(std::get<KeyOutput>(restored).key == make_public_key(0xAA));
}

// MultisignatureOutput
TEST_CASE("MultisignatureOutput round-trip", "[serialization][transaction]")
{
  MultisignatureOutput original{};
  original.keys.push_back(make_public_key(0x11));
  original.keys.push_back(make_public_key(0x22));
  original.keys.push_back(make_public_key(0x33));
  original.required_signature_count = 2;
  original.term = 50;

  TransactionOutputTarget var = original;
  auto blob = to_raw_binary(var);
  auto restored = from_raw_binary<TransactionOutputTarget>(blob);

  REQUIRE(std::holds_alternative<MultisignatureOutput>(restored));
  const auto &mo = std::get<MultisignatureOutput>(restored);
  REQUIRE(mo.keys.size() == 3);
  REQUIRE(mo.keys[0] == make_public_key(0x11));
  REQUIRE(mo.keys[2] == make_public_key(0x33));
  REQUIRE(mo.required_signature_count == 2);
  REQUIRE(mo.term == 50);
}

// TransactionOutput
TEST_CASE("TransactionOutput round-trip", "[serialization][transaction]")
{
  TransactionOutput original{};
  original.amount = 100000000;
  KeyOutput ko{};
  ko.key = make_public_key(0xBB);
  original.target = ko;

  auto blob = to_raw_binary(original);
  auto restored = from_raw_binary<TransactionOutput>(blob);

  REQUIRE(restored.amount == 100000000);
  REQUIRE(std::holds_alternative<KeyOutput>(restored.target));
  REQUIRE(std::get<KeyOutput>(restored.target).key == make_public_key(0xBB));
}

// TransactionPrefix
TEST_CASE("TransactionPrefix round-trip", "[serialization][transaction]")
{
  SECTION("Minimal transaction")
  {
    TransactionPrefix original{};
    original.version = 1;
    original.unlock_time = 0;

    auto blob = to_raw_binary(original);
    auto restored = from_raw_binary<TransactionPrefix>(blob);

    REQUIRE(restored.version == 1);
    REQUIRE(restored.unlock_time == 0);
    REQUIRE(restored.inputs.empty());
    REQUIRE(restored.outputs.empty());
    REQUIRE(restored.extra.empty());
  }

  SECTION("With inputs and outputs")
  {
    TransactionPrefix original{};
    original.version = 1;
    original.unlock_time = 10;

    BaseInput bi{};
    bi.block_index = 100;
    original.inputs.push_back(bi);

    TransactionOutput out{};
    out.amount = 5000;
    KeyOutput ko{};
    ko.key = make_public_key(0xCC);
    out.target = ko;
    original.outputs.push_back(out);

    original.extra = {0x01, 0xAA, 0xBB, 0xCC};

    auto blob = to_raw_binary(original);
    auto restored = from_raw_binary<TransactionPrefix>(blob);

    REQUIRE(restored.version == 1);
    REQUIRE(restored.unlock_time == 10);
    REQUIRE(restored.inputs.size() == 1);
    REQUIRE(restored.outputs.size() == 1);
    REQUIRE(restored.extra.size() == 4);
    REQUIRE(restored.extra[0] == 0x01);
  }
}

// Full Transaction
TEST_CASE("Full Transaction round-trip", "[serialization][transaction]")
{
  Transaction original{};
  original.version = 1;
  original.unlock_time = 0;

  KeyInput ki{};
  ki.amount = 1000;
  ki.output_indexes = {3, 7};
  ki.key_image = make_key_image(0x10);
  original.inputs.push_back(ki);

  TransactionOutput out{};
  out.amount = 900;
  KeyOutput ko{};
  ko.key = make_public_key(0x20);
  out.target = ko;
  original.outputs.push_back(out);

  original.extra = {0x01, 0x02, 0x03};

  // One input with 2 ring members → 2 signatures
  original.signatures = {
      {make_signature(0x30), make_signature(0x31)}};

  auto blob = to_raw_binary(original);
  auto restored = from_raw_binary<Transaction>(blob);

  REQUIRE(restored.version == 1);
  REQUIRE(restored.inputs.size() == 1);
  REQUIRE(restored.outputs.size() == 1);
  REQUIRE(restored.signatures.size() == 1);
  REQUIRE(restored.signatures[0].size() == 2);
  REQUIRE(signatures_equal(restored.signatures[0][0], make_signature(0x30)));
  REQUIRE(signatures_equal(restored.signatures[0][1], make_signature(0x31)));
}

// BlockHeader
TEST_CASE("BlockHeader round-trip", "[serialization][block]")
{
  BlockHeader original{};
  original.major_version = 5;
  original.minor_version = 2;
  original.timestamp = 1700000000;
  original.previous_block_hash = make_hash(0xAA);
  original.nonce = 0xDEADBEEF;

  auto blob = to_raw_binary(original);
  auto restored = from_raw_binary<BlockHeader>(blob);

  REQUIRE(restored.major_version == 5);
  REQUIRE(restored.minor_version == 2);
  REQUIRE(restored.timestamp == 1700000000);
  REQUIRE(restored.previous_block_hash == make_hash(0xAA));
  REQUIRE(restored.nonce == 0xDEADBEEF);
}

// Full Block
TEST_CASE("Full Block round-trip", "[serialization][block]")
{
  SECTION("Minimal block with coinbase only")
  {
    Block original{};
    original.major_version = 5;
    original.minor_version = 0;
    original.timestamp = 1700000500;
    original.previous_block_hash = make_hash(0xBB);
    original.nonce = 12345678;

    // Minimal coinbase transaction
    original.base_transaction.version = 1;
    original.base_transaction.unlock_time = 60;

    BaseInput bi{};
    bi.block_index = 50000;
    original.base_transaction.inputs.push_back(bi);

    TransactionOutput cb_out{};
    cb_out.amount = 10000000000ULL;
    KeyOutput cb_ko{};
    cb_ko.key = make_public_key(0xEE);
    cb_out.target = cb_ko;
    original.base_transaction.outputs.push_back(cb_out);

    // No transaction_hashes — just coinbase

    auto blob = to_raw_binary(original);
    auto restored = from_raw_binary<Block>(blob);

    REQUIRE(restored.major_version == 5);
    REQUIRE(restored.minor_version == 0);
    REQUIRE(restored.timestamp == 1700000500);
    REQUIRE(restored.previous_block_hash == make_hash(0xBB));
    REQUIRE(restored.nonce == 12345678);
    REQUIRE(restored.base_transaction.version == 1);
    REQUIRE(restored.base_transaction.unlock_time == 60);
    REQUIRE(restored.base_transaction.inputs.size() == 1);
    REQUIRE(std::holds_alternative<BaseInput>(restored.base_transaction.inputs[0]));
    REQUIRE(std::get<BaseInput>(restored.base_transaction.inputs[0]).block_index == 50000);
    REQUIRE(restored.transaction_hashes.empty());
  }

  SECTION("Block with transaction hashes")
  {
    Block original{};
    original.major_version = 5;
    original.minor_version = 0;
    original.timestamp = 1700000500;
    original.previous_block_hash = make_hash(0xBB);
    original.nonce = 12345678;

    // Coinbase
    original.base_transaction.version = 1;
    original.base_transaction.unlock_time = 60;
    BaseInput bi{};
    bi.block_index = 50000;
    original.base_transaction.inputs.push_back(bi);
    TransactionOutput cb_out{};
    cb_out.amount = 10000000000ULL;
    KeyOutput cb_ko{};
    cb_ko.key = make_public_key(0xEE);
    cb_out.target = cb_ko;
    original.base_transaction.outputs.push_back(cb_out);

    // Transaction hashes
    original.transaction_hashes.push_back(make_hash(0x01));
    original.transaction_hashes.push_back(make_hash(0x02));
    original.transaction_hashes.push_back(make_hash(0x03));

    auto blob = to_raw_binary(original);
    auto restored = from_raw_binary<Block>(blob);

    REQUIRE(restored.transaction_hashes.size() == 3);
    REQUIRE(restored.transaction_hashes[0] == make_hash(0x01));
    REQUIRE(restored.transaction_hashes[2] == make_hash(0x03));
    REQUIRE(restored.base_transaction.version == 1);
    REQUIRE(restored.base_transaction.inputs.size() == 1);
  }
}

// Block with zero transaction_hashes
TEST_CASE("Block with empty transaction hashes", "[serialization][block]")
{
  Block original{};
  original.major_version = 5;
  original.minor_version = 0;
  original.timestamp = 100;
  original.previous_block_hash = make_hash(0xFF);
  original.nonce = 0;

  original.base_transaction.version = 1;
  original.base_transaction.unlock_time = 0;
  BaseInput bi{};
  bi.block_index = 0;
  original.base_transaction.inputs.push_back(bi);

  // No transaction_hashes — only coinbase

  auto blob = to_raw_binary(original);
  auto restored = from_raw_binary<Block>(blob);

  REQUIRE(restored.transaction_hashes.empty());
  REQUIRE(restored.base_transaction.inputs.size() == 1);
}

// Determinism
TEST_CASE("Block serialization is deterministic", "[serialization][block]")
{
  Block original{};
  original.major_version = 5;
  original.minor_version = 0;
  original.timestamp = 1700000000;
  original.previous_block_hash = make_hash(0xAA);
  original.nonce = 42;

  original.base_transaction.version = 1;
  original.base_transaction.unlock_time = 0;

  BaseInput bi{};
  bi.block_index = 100;
  original.base_transaction.inputs.push_back(bi);

  auto blob1 = to_raw_binary(original);
  auto blob2 = to_raw_binary(original);

  REQUIRE(blob1.size() == blob2.size());
  REQUIRE(blob1 == blob2);
}

// Size sanity
TEST_CASE("Block serialization size sanity", "[serialization][block]")
{
  Block original{};
  original.major_version = 5;
  original.minor_version = 0;
  original.timestamp = 1700000000;
  original.previous_block_hash = make_hash(0xAA);
  original.nonce = 42;

  original.base_transaction.version = 1;
  original.base_transaction.unlock_time = 0;

  BaseInput bi{};
  bi.block_index = 100;
  original.base_transaction.inputs.push_back(bi);

  TransactionOutput cb_out{};
  cb_out.amount = 10000000000ULL;
  KeyOutput cb_ko{};
  cb_ko.key = make_public_key(0xEE);
  cb_out.target = cb_ko;
  original.base_transaction.outputs.push_back(cb_out);

  auto blob = to_raw_binary(original);

  // Block header ~40 bytes + minimal coinbase ~100 bytes
  // Should be well under 1000 bytes
  REQUIRE(blob.size() > 50);
  REQUIRE(blob.size() < 1000);
}

// Transaction with multiple inputs/outputs
TEST_CASE("Transaction with multiple inputs and outputs", "[serialization][transaction]")
{
  Transaction original{};
  original.version = 1;
  original.unlock_time = 0;

  // 3 inputs
  for (int i = 0; i < 3; ++i)
  {
    KeyInput ki{};
    ki.amount = static_cast<uint64_t>(1000 * (i + 1));
    ki.output_indexes = {static_cast<uint32_t>(i), static_cast<uint32_t>(i + 1)};
    ki.key_image = make_key_image(static_cast<uint8_t>(0x10 + i));
    original.inputs.push_back(ki);
  }

  // 5 outputs
  for (int i = 0; i < 5; ++i)
  {
    TransactionOutput out{};
    out.amount = static_cast<uint64_t>(500 * (i + 1));
    KeyOutput ko{};
    ko.key = make_public_key(static_cast<uint8_t>(0x20 + i));
    out.target = ko;
    original.outputs.push_back(out);
  }

  original.extra = {0x01, 0xAA};

  // Each input has 2 ring members
  original.signatures = {
      {make_signature(0x30), make_signature(0x31)},
      {make_signature(0x32), make_signature(0x33)},
      {make_signature(0x34), make_signature(0x35)}};

  auto blob = to_raw_binary(original);
  auto restored = from_raw_binary<Transaction>(blob);

  REQUIRE(restored.inputs.size() == 3);
  REQUIRE(restored.outputs.size() == 5);
  REQUIRE(restored.signatures.size() == 3);
  REQUIRE(restored.signatures[0].size() == 2);
  REQUIRE(restored.signatures[2].size() == 2);
  REQUIRE(signatures_equal(restored.signatures[2][0], make_signature(0x34)));
  REQUIRE(std::get<KeyInput>(restored.inputs[2]).amount == 3000);
  REQUIRE(restored.outputs[4].amount == 2500);
}

// AccountPublicAddress
TEST_CASE("AccountPublicAddress round-trip", "[serialization][account]")
{
  AccountPublicAddress original{};
  original.spend_public_key = make_public_key(0x50);
  original.view_public_key = make_public_key(0x51);

  auto blob = to_raw_binary(original);
  auto restored = from_raw_binary<AccountPublicAddress>(blob);

  REQUIRE(restored.spend_public_key == make_public_key(0x50));
  REQUIRE(restored.view_public_key == make_public_key(0x51));
}

// AccountKeys
TEST_CASE("AccountKeys round-trip", "[serialization][account]")
{
  AccountKeys original{};
  original.address.spend_public_key = make_public_key(0x60);
  original.address.view_public_key = make_public_key(0x61);

  crypto::SecretKey sk{};
  sk.fill(0x42);
  original.spend_secret_key = sk;
  sk.fill(0x43);
  original.view_secret_key = sk;

  auto blob = to_raw_binary(original);
  auto restored = from_raw_binary<AccountKeys>(blob);

  REQUIRE(restored.address.spend_public_key == original.address.spend_public_key);
  REQUIRE(restored.address.view_public_key == original.address.view_public_key);
  REQUIRE(restored.spend_secret_key == original.spend_secret_key);
  REQUIRE(restored.view_secret_key == original.view_secret_key);
}

// Variant type exhaustive
TEST_CASE("All input types round-trip through variant", "[serialization][transaction]")
{
  SECTION("BaseInput tag 0xFF")
  {
    BaseInput bi{};
    bi.block_index = 999;
    TransactionInput var = bi;

    auto blob = to_raw_binary(var);
    auto restored = from_raw_binary<TransactionInput>(blob);

    REQUIRE(std::holds_alternative<BaseInput>(restored));
    REQUIRE(std::get<BaseInput>(restored).block_index == 999);
  }

  SECTION("KeyInput tag 0x02")
  {
    KeyInput ki{};
    ki.amount = 500;
    ki.output_indexes = {42};
    ki.key_image = make_key_image(0x77);
    TransactionInput var = ki;

    auto blob = to_raw_binary(var);
    auto restored = from_raw_binary<TransactionInput>(blob);

    REQUIRE(std::holds_alternative<KeyInput>(restored));
    REQUIRE(std::get<KeyInput>(restored).amount == 500);
  }

  SECTION("MultisignatureInput tag 0x03")
  {
    MultisignatureInput mi{};
    mi.amount = 10000;
    mi.signature_count = 5;
    mi.output_index = 3;
    mi.term = 200;
    TransactionInput var = mi;

    auto blob = to_raw_binary(var);
    auto restored = from_raw_binary<TransactionInput>(blob);

    REQUIRE(std::holds_alternative<MultisignatureInput>(restored));
    REQUIRE(std::get<MultisignatureInput>(restored).signature_count == 5);
  }
}

// Unknown variant tag throws
TEST_CASE("Unknown variant tag throws on deserialize", "[serialization][transaction]")
{
  // Manually craft bytes with an unknown input tag (0x99)
  std::vector<uint8_t> bad_bytes = {0x99, 0x01};

  REQUIRE_THROWS(from_raw_binary<TransactionInput>(bad_bytes));
}