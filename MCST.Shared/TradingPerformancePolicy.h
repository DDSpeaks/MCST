#pragma once
#include <string>
#include <cstdint>
#include <limits>
#include <vector>
namespace mcst {
// A zero without a currency carries no exchange exposure. Only for History.
inline bool HistoryZero(std::wstring text) {
    for(auto& c:text) if(c==0xa0 || c==0x202f || c==L'\t')c=L' ';
    auto first=text.find_first_not_of(L' ');
    if(first==std::wstring::npos)return false;
    text=text.substr(first,text.find_last_not_of(L' ')-first+1);
    if(text.front()==L'+' || text.front()==L'-')text.erase(0,1);
    return text==L"0" || text==L"0.0" || text==L"0,0" || text==L"0.00" || text==L"0,00";
}
// Currency is mandatory. No implicit conversion, guessed decimal locale or floating-point totals.
inline bool ParseReportedMoney(std::wstring text,std::wstring& currency,std::int64_t& cents) {
    currency.clear();cents=0;
    for(auto& ch:text)if(ch==0xA0||ch==0x202F||ch==L'\t')ch=L' ';
    const auto trim=[](std::wstring& v){const auto a=v.find_first_not_of(L' ');if(a==std::wstring::npos){v.clear();return;}v=v.substr(a,v.find_last_not_of(L' ')-a+1);};
    trim(text);bool negative=false;
    if(text.size()>1&&text.front()==L'('&&text.back()==L')'){negative=true;text=text.substr(1,text.size()-2);trim(text);}
    for(std::size_t i=0;i<text.size();) {
        if(text[i]==0x20AC){if(!currency.empty()&&currency!=L"EUR")return false;currency=L"EUR";text.erase(i,1);continue;}
        if(text[i]>=L'A'&&text[i]<=L'Z') {
            auto j=i;while(j<text.size()&&text[j]>=L'A'&&text[j]<=L'Z')++j;
            if(j-i!=3)return false;
            const auto found=text.substr(i,3);
            if(!currency.empty()&&currency!=found)return false;
            currency=found;text.erase(i,3);continue;
        }
        ++i;
    }
    if(currency.empty())return false;
    trim(text);
    if(!text.empty()&&(text.front()==L'-'||text.front()==L'+')){if(negative)return false;negative=text.front()==L'-';text.erase(0,1);trim(text);}
    if(text.empty())return false;
    for(auto ch:text)if((ch<L'0'||ch>L'9')&&ch!=L'.'&&ch!=L','&&ch!=L' ')return false;
    const auto dot=text.find_last_of(L'.'),comma=text.find_last_of(L',');
    std::size_t decimal=std::wstring::npos;
    if(dot!=std::wstring::npos&&comma!=std::wstring::npos)decimal=(dot>comma?dot:comma);
    else {
        const auto pos=dot!=std::wstring::npos?dot:comma;
        if(pos!=std::wstring::npos&&text.find(text[pos])==pos) {
            const auto digits=text.size()-pos-1;
            if(digits==1||digits==2)decimal=pos;
            else return false; // A lone separator with 3 trailing digits is ambiguous.
        }
    }
    std::wstring whole=decimal==std::wstring::npos?text:text.substr(0,decimal);
    const auto fraction=decimal==std::wstring::npos?L"":text.substr(decimal+1);
    if(decimal!=std::wstring::npos&&(fraction.empty()||fraction.size()>2))return false;
    for(auto ch:fraction)if(ch<L'0'||ch>L'9')return false;
    wchar_t grouping=0;
    for(auto ch:whole)if(ch<L'0'||ch>L'9'){if(grouping&&grouping!=ch)return false;grouping=ch;}
    if(decimal!=std::wstring::npos&&grouping==text[decimal])return false;
    std::vector<std::wstring> groups;std::size_t start=0;
    for(std::size_t i=0;i<=whole.size();++i)if(i==whole.size()||(grouping&&whole[i]==grouping)){groups.push_back(whole.substr(start,i-start));start=i+1;}
    if(groups.empty()||groups[0].empty()||(grouping&&groups[0].size()>3))return false;
    std::uint64_t amount=0;const auto maximum=static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)());
    for(std::size_t g=0;g<groups.size();++g){if(g&&groups[g].size()!=3)return false;for(auto ch:groups[g]){if(ch<L'0'||ch>L'9')return false;auto digit=static_cast<unsigned>(ch-L'0');if(amount>(maximum-digit)/10)return false;amount=amount*10+digit;}}
    const auto minor=fraction.empty()?0u:static_cast<unsigned>((fraction[0]-L'0')*10+(fraction.size()==2?fraction[1]-L'0':0));
    if(amount>(maximum-minor)/100)return false;
    cents=static_cast<std::int64_t>(amount*100+minor);if(negative)cents=-cents;return true;
}
// User-selected default: a bare $ means USD. Explicit currency codes take priority.
inline std::wstring ResolveReportedDollar(std::wstring text, const std::wstring& verifiedCurrency)
{
    const auto dollar = text.find(L'$');
    if (dollar == std::wstring::npos || text.find(L'$', dollar + 1) != std::wstring::npos) return text;
    std::wstring candidate = text; candidate[dollar] = L' ';
    std::wstring currency; std::int64_t amount = 0;
    // CAD $ / AUD $ and other explicit codes retain their original meaning.
    if (ParseReportedMoney(candidate, currency, amount)) return candidate;
    if (!verifiedCurrency.empty() && verifiedCurrency != L"USD") return text;
    const auto first = candidate.find_first_not_of(L" \t\u00A0\u202F");
    const auto last = candidate.find_last_not_of(L" \t\u00A0\u202F");
    if (first != std::wstring::npos && candidate[first] == L'(' && candidate[last] == L')')
        candidate.insert(last, L" USD");
    else candidate += L" USD";
    return ParseReportedMoney(candidate, currency, amount) && currency == L"USD" ? candidate : text;
}
inline bool AddReportedMoney(std::int64_t& total,std::int64_t value) {
    if((value>0&&total>(std::numeric_limits<std::int64_t>::max)()-value)||(value<0&&total<(std::numeric_limits<std::int64_t>::min)()-value))return false;
    total+=value;return true;
}
inline std::wstring ReportedMoneyText(std::int64_t cents) {
    const std::uint64_t magnitude=cents<0?static_cast<std::uint64_t>(-(cents+1))+1:static_cast<std::uint64_t>(cents);
    const auto fraction=magnitude%100;
    return std::wstring(cents<0?L"-":L"")+std::to_wstring(magnitude/100)+L"."+(fraction<10?L"0":L"")+std::to_wstring(fraction);
}
}
