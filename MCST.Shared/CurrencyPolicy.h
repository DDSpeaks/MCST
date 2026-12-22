#pragma once
#include <string>
namespace mcst {
// Single currency recognition policy for reported money and entry prices.
// A bare $ means USD by user policy; an explicit ISO code takes priority.
// Strip currency tokens only. Numeric precision, sign and separators are
// interpreted by the caller's amount/price parser.
inline bool ExtractReportedCurrency(std::wstring& text,std::wstring& currency) {
    currency.clear();
    std::wstring code,otherSymbol;
    unsigned dollars=0,euros=0;
    for(std::size_t i=0;i<text.size();) {
        const auto ch=text[i];
        if(ch==L'$'||ch==0x20ac) {
            if(ch==L'$')++dollars;else ++euros;
            if(dollars>1||euros>1||(dollars&&euros))return false;
            text.erase(i,1);continue;
        }
        // Preserve the entry-price parser's unresolved symbol representation.
        // Money totals require a three-letter code and reject these symbols.
        if(ch==0x00a3||ch==0x00a5) {
            const std::wstring symbol(1,ch);
            if(!otherSymbol.empty()&&otherSymbol!=symbol)return false;
            otherSymbol=symbol;text.erase(i,1);continue;
        }
        if(ch>=L'A'&&ch<=L'Z') {
            auto end=i;while(end<text.size()&&text[end]>=L'A'&&text[end]<=L'Z')++end;
            if(end-i!=3)return false;
            const auto token=text.substr(i,3);
            if(!code.empty()&&code!=token)return false;
            code=token;text.erase(i,3);continue;
        }
        ++i;
    }
    if(!otherSymbol.empty()) {
        if(!code.empty()||dollars||euros)return false;
        currency=otherSymbol;return true;
    }
    if(euros&&!code.empty()&&code!=L"EUR")return false;
    currency=!code.empty()?code:euros?L"EUR":dollars?L"USD":L"";
    return true;
}
}
