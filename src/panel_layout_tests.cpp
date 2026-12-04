#include "overlay_panel.cpp"
#include <iostream>

int main() {
 using namespace InteractionPanel;
 expanded=true;
 width=620;
 height=720;
 auto tabs=PageTabs(82);
 if(tabs.size()!=8 || FixedRowsEnd!=150)return 1;
 for(const auto& tab:tabs){
  page=tab.id;
  Build();
  if(rows.size()<=2 || rows[0].action!=Action::ActorBar || rows[1].action!=Action::Page)return 2;
 }
 Row offset;
 offset.action=Action::AttachmentTuning;offset.slider=true;offset.low=-5;offset.high=5;offset.step=.1f;offset.index=2;
 rows={offset};
 static Command last{};
 execute=[](Command command){last=command;};
 if(StepButtonAt(offset,SliderStart(false,0)+5)!=-1 || StepButtonAt(offset,SliderEnd(false)-5)!=1)return 8;
 StepTune(0,1);StepTune(0,1);
 if(last.action!=Action::AttachmentTuning||last.index!=2||std::abs(last.value-.2f)>.0001f)return 9;
 rows[0].value=-5;StepTune(0,-1);if(last.value!=-5)return 10;
 rows[0].action=Action::ExternalValue;rows[0].step=1;StepTune(0,1);if(last.value!=-4)return 11;
 std::cout << "Eight tabs and fine-step buttons passed.\n";
}
