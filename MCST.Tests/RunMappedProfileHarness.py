"""Compile the actual new matcher with the existing isolated synthetic MC fixture.
No native vendor code executed; no production installation.
"""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).resolve().parents[1]
src=(root/'MCST.TrackerBridgeHost/MCTrackerBridge.cpp').read_text(encoding='utf-8-sig')
a=src.index('    TrackerCompatibilityProfile PrepareVerifiedMappedTrackerProfile(')
b=src.index('    // Passive inventory only.',a)
recipe=src[a:b]
# existing fixture declarations + mocked providers; use actual recipe body.
fixture=(root/'MCST.Tests/GuidedTrackerSessionHarness.cpp').read_text(encoding='utf-8-sig')
idx=fixture.index('#include "../MCST.TrackerBridgeHost/GuidedTrackerValidation.inl"')
mock=fixture[:idx].replace('"../MCST.Shared/','"MCST.Shared/')
main=r'''
std::wstring GuidedCurrentGetterCode(){return L"fixture";}
int main(){
 useMapped=true;
 const auto s=TestSnapshot();
 for(unsigned i=0;i<5;++i)pageObjects[i][0]=s.atonpTrackerBase+0x200000+i*0x100;
 auto p=PrepareVerifiedMappedTrackerProfile(s);
 if(!p.matched||p.mode!=L"mapped_verified_current"||p.isolatedTrial||p.requiredGetterCode!=L"11"||
    p.rowsOffset1!=0xC78||p.rowsOffset2!=0xC7C||p.mappedPageTypes[4].size()!=1)return 1;
 auto wrong=s;wrong.atonpTrackerPeTimestamp++;if(PrepareVerifiedMappedTrackerProfile(wrong).matched)return 2;
 wrong=s;wrong.trackerInSameProcess=false;if(PrepareVerifiedMappedTrackerProfile(wrong).matched)return 3;
 useMapped=false;if(PrepareVerifiedMappedTrackerProfile(s).matched)return 4;
 if(getterCalls||writes)return 5;
 std::cout<<"Actual mapped normal profile selection: exact image, live witness, page types, blocked unknown and no getter at selection: PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'profile.cpp';p.write_text('#include "MCST.Shared/TrackerNativeAuthorizationPolicy.h"\n'+mock+recipe+main)
 exe=Path(d)/'profile'
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
