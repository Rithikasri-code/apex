#include <iostream>
#include <cassert>
#include "../include/apex/protocol/fix_types.hpp"
#include "../include/apex/protocol/fix_message.hpp"
#include "../include/apex/protocol/fix_parser.hpp"
#include "../include/apex/protocol/fix_generator.hpp"

using namespace apex::protocol;

void test_parse_new_order_single() {
    std::cout << "[Test] Parsing NewOrderSingle (FIX 35=D)... ";
    std::string fix_raw = "8=FIX.4.2|9=78|35=D|49=CLIENT|56=APEX|34=1|11=ORD-9912|55=BTC-USD|54=1|38=250|44=64250.50|40=2|59=1|10=188|";
    // Replace pipe with SOH
    for (char& c : fix_raw) {
        if (c == '|') c = SOH;
    }

    FixParser::ParsedMessage msg;
    bool ok = FixParser::parse(fix_raw, msg);
    assert(ok);
    assert(msg.msg_type == FixMsgType::NewOrderSingle);
    assert(msg.get_value(tags::ClOrdID) == "ORD-9912");
    assert(msg.get_value(tags::Symbol) == "BTC-USD");

    const auto* side_field = msg.get_field(tags::Side);
    assert(side_field != nullptr);
    assert(side_field->as_char() == side::Buy);

    const auto* qty_field = msg.get_field(tags::OrderQty);
    assert(qty_field != nullptr);
    assert(qty_field->as_int() == 250);

    const auto* price_field = msg.get_field(tags::Price);
    assert(price_field != nullptr);
    assert(price_field->as_price_fixed(100) == 6425050);

    std::cout << "PASSED\n";
}

void test_execution_report_generation() {
    std::cout << "[Test] Generating ExecutionReport (FIX 35=8)... ";
    std::string report = FixGenerator::format_execution_report(
        101, "ORD-9912", 10001, 50001,
        exec_status::Filled, exec_status::Filled,
        "BTC-USD", side::Buy, 250, 642505000, 250, 642505000, 0, 250
    );

    assert(!report.empty());
    assert(report.find("35=8") != std::string::npos);
    assert(report.find("11=ORD-9912") != std::string::npos);
    assert(report.find("39=2") != std::string::npos); // Filled

    FixParser::ParsedMessage parsed;
    bool ok = FixParser::parse(report, parsed);
    assert(ok);
    assert(parsed.msg_type == FixMsgType::ExecutionReport);
    assert(parsed.valid_checksum);
    assert(parsed.get_value(tags::ClOrdID) == "ORD-9912");

    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== Apex FIX Protocol Suite ===\n";
    test_parse_new_order_single();
    test_execution_report_generation();
    std::cout << "All FIX protocol tests passed successfully!\n";
    return 0;
}
