#include "../MCST.Shared/TrackerValidationUiPolicy.h"
#include <stdexcept>
#include <iostream>
int main() {
    const auto check=[](bool ok,const char* text){if(!ok)throw std::runtime_error(text);};
    std::array<unsigned,4> phase{};
    std::array<mcst::TrackerPageComparison,4> pages{};
    const auto blocked=[&]{return mcst::TrackerSaveProblem(phase,pages,true,false,false,false);};
    check(blocked().find("Accounts")!=std::string::npos,"Missing actionable page reason");
    for(std::size_t p=0;p<4;++p) {
        phase[p]=3;pages[p].fullRead=true;pages[p].expectedRows=p==1?0:2;
        check(!mcst::TrackerConfirmProblem(phase[p],pages[p]).empty(),"Unchecked comparison accepted");
        pages[p].compared=true;pages[p].observedRows="10000";
        check(mcst::TrackerConfirmProblem(phase[p],pages[p]).find("differs")!=std::string::npos,"Capacity accepted as row count");
        pages[p].observedRows=std::to_string(pages[p].expectedRows);
        pages[p].reference=p==1?"":"sample\twith\ncontrol\\characters";
        check(mcst::TrackerConfirmProblem(phase[p],pages[p]).empty(),"Correct count/reference failed");
        phase[p]=4;
        if(p<3)check(!blocked().empty(),"Save enabled before all confirmations");
    }
    check(blocked().empty(),"Confirmed mixed empty/non-empty pages did not enable Save");
    check(pages[0].observedRows=="2"&&pages[1].observedRows=="0"&&pages[0].compared,"Page drafts were not retained");
    check(!mcst::TrackerSaveProblem(phase,pages,true,true,false,false).empty(),"Save while busy");
    check(!mcst::TrackerSaveProblem(phase,pages,false,false,false,false).empty(),"Save while disconnected");
    check(!mcst::TrackerSaveProblem(phase,pages,true,false,true,false).empty(),"Repeat saved commit");
    check(!mcst::TrackerSaveProblem(phase,pages,true,false,false,true).empty(),"Save during cancellation");
    pages[0].expectedRows=pages[2].expectedRows=pages[3].expectedRows=0;
    check(blocked().find("All four pages are empty")!=std::string::npos,"All-empty profile authorized");
    pages[0].fullRead=false;
    check(!blocked().empty(),"Uncaptured page authorized");
    std::cout<<"Tracker confirmation UI policy tests passed.\n";
}
