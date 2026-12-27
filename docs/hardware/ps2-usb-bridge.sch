<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE eagle SYSTEM "eagle.dtd">
<eagle version="9.6.2">
  <drawing>
    <settings>
      <setting alwaysvectorfont="no"/>
      <setting verticaltext="up"/>
    </settings>
    <grid distance="0.1" unitdist="inch" unit="inch" style="lines" multiple="1" display="yes" altdistance="0.01" altunitdist="inch" altunit="inch"/>
    <layers>
      <layer number="1" name="Top" color="4" fill="1" visible="yes" active="yes"/>
      <layer number="16" name="Bottom" color="1" fill="1" visible="yes" active="yes"/>
      <layer number="17" name="Pads" color="2" fill="1" visible="yes" active="yes"/>
      <layer number="18" name="Vias" color="2" fill="1" visible="yes" active="yes"/>
      <layer number="20" name="Dimension" color="15" fill="1" visible="yes" active="yes"/>
      <layer number="21" name="tPlace" color="7" fill="1" visible="yes" active="yes"/>
      <layer number="25" name="tNames" color="7" fill="1" visible="yes" active="yes"/>
      <layer number="27" name="tValues" color="7" fill="1" visible="yes" active="yes"/>
      <layer number="91" name="Nets" color="2" fill="1" visible="yes" active="yes"/>
      <layer number="92" name="Busses" color="1" fill="1" visible="yes" active="yes"/>
      <layer number="93" name="Pins" color="2" fill="1" visible="yes" active="yes"/>
      <layer number="94" name="Symbols" color="4" fill="1" visible="yes" active="yes"/>
      <layer number="95" name="Names" color="7" fill="1" visible="yes" active="yes"/>
      <layer number="96" name="Values" color="7" fill="1" visible="yes" active="yes"/>
      <layer number="97" name="Info" color="7" fill="1" visible="yes" active="yes"/>
      <layer number="98" name="Guide" color="6" fill="1" visible="yes" active="yes"/>
    </layers>
    <schematic xreflabel="%F%N/%S.%C%R" xrefpart="/%S.%C%R">
      <libraries>
        <library name="ps2-usb-bridge">
          <packages>
            <package name="RPI_PICO_DIP40">
              <pad name="1" x="-8.89" y="25.4" drill="0.9"/>
              <pad name="2" x="-8.89" y="22.86" drill="0.9"/>
              <pad name="3" x="-8.89" y="20.32" drill="0.9"/>
              <pad name="4" x="-8.89" y="17.78" drill="0.9"/>
              <pad name="5" x="-8.89" y="15.24" drill="0.9"/>
              <pad name="6" x="-8.89" y="12.7" drill="0.9"/>
              <pad name="7" x="-8.89" y="10.16" drill="0.9"/>
              <pad name="8" x="-8.89" y="7.62" drill="0.9"/>
              <pad name="9" x="-8.89" y="5.08" drill="0.9"/>
              <pad name="10" x="-8.89" y="2.54" drill="0.9"/>
              <pad name="11" x="-8.89" y="0.0" drill="0.9"/>
              <pad name="12" x="-8.89" y="-2.54" drill="0.9"/>
              <pad name="13" x="-8.89" y="-5.08" drill="0.9"/>
              <pad name="14" x="-8.89" y="-7.62" drill="0.9"/>
              <pad name="15" x="-8.89" y="-10.16" drill="0.9"/>
              <pad name="16" x="-8.89" y="-12.7" drill="0.9"/>
              <pad name="17" x="-8.89" y="-15.24" drill="0.9"/>
              <pad name="18" x="-8.89" y="-17.78" drill="0.9"/>
              <pad name="19" x="-8.89" y="-20.32" drill="0.9"/>
              <pad name="20" x="-8.89" y="-22.86" drill="0.9"/>
              <pad name="40" x="8.89" y="25.4" drill="0.9"/>
              <pad name="39" x="8.89" y="22.86" drill="0.9"/>
              <pad name="38" x="8.89" y="20.32" drill="0.9"/>
              <pad name="37" x="8.89" y="17.78" drill="0.9"/>
              <pad name="36" x="8.89" y="15.24" drill="0.9"/>
              <pad name="35" x="8.89" y="12.7" drill="0.9"/>
              <pad name="34" x="8.89" y="10.16" drill="0.9"/>
              <pad name="33" x="8.89" y="7.62" drill="0.9"/>
              <pad name="32" x="8.89" y="5.08" drill="0.9"/>
              <pad name="31" x="8.89" y="2.54" drill="0.9"/>
              <pad name="30" x="8.89" y="0.0" drill="0.9"/>
              <pad name="29" x="8.89" y="-2.54" drill="0.9"/>
              <pad name="28" x="8.89" y="-5.08" drill="0.9"/>
              <pad name="27" x="8.89" y="-7.62" drill="0.9"/>
              <pad name="26" x="8.89" y="-10.16" drill="0.9"/>
              <pad name="25" x="8.89" y="-12.7" drill="0.9"/>
              <pad name="24" x="8.89" y="-15.24" drill="0.9"/>
              <pad name="23" x="8.89" y="-17.78" drill="0.9"/>
              <pad name="22" x="8.89" y="-20.32" drill="0.9"/>
              <pad name="21" x="8.89" y="-22.86" drill="0.9"/>
            </package>
            <package name="BSS138_MOD12">
              <pad name="1" x="-6.35" y="7.62" drill="0.9"/>
              <pad name="2" x="-6.35" y="5.08" drill="0.9"/>
              <pad name="3" x="-6.35" y="2.54" drill="0.9"/>
              <pad name="4" x="-6.35" y="0.0" drill="0.9"/>
              <pad name="5" x="-6.35" y="-2.54" drill="0.9"/>
              <pad name="6" x="-6.35" y="-5.08" drill="0.9"/>
              <pad name="12" x="6.35" y="7.62" drill="0.9"/>
              <pad name="11" x="6.35" y="5.08" drill="0.9"/>
              <pad name="10" x="6.35" y="2.54" drill="0.9"/>
              <pad name="9" x="6.35" y="0.0" drill="0.9"/>
              <pad name="8" x="6.35" y="-2.54" drill="0.9"/>
              <pad name="7" x="6.35" y="-5.08" drill="0.9"/>
            </package>
            <package name="USB_A_HOST_4P">
              <pad name="1" x="0" y="0.0" drill="0.9"/>
              <pad name="2" x="0" y="-2.54" drill="0.9"/>
              <pad name="3" x="0" y="-5.08" drill="0.9"/>
              <pad name="4" x="0" y="-7.62" drill="0.9"/>
            </package>
            <package name="FFC_6PIN">
              <pad name="1" x="0" y="0.0" drill="0.9"/>
              <pad name="2" x="0" y="-2.54" drill="0.9"/>
              <pad name="3" x="0" y="-5.08" drill="0.9"/>
              <pad name="4" x="0" y="-7.62" drill="0.9"/>
              <pad name="5" x="0" y="-10.16" drill="0.9"/>
              <pad name="6" x="0" y="-12.7" drill="0.9"/>
            </package>
            <package name="AXIAL_R">
              <pad name="1" x="-5.08" y="0" drill="0.8"/>
              <pad name="2" x="5.08" y="0" drill="0.8"/>
            </package>
          </packages>
          <symbols>
            <symbol name="RPI_PICO">
              <wire x1="-15.24" y1="-25.4" x2="15.24" y2="-25.4" width="0.254" layer="94"/>
              <wire x1="15.24" y1="-25.4" x2="15.24" y2="27.94" width="0.254" layer="94"/>
              <wire x1="15.24" y1="27.94" x2="-15.24" y2="27.94" width="0.254" layer="94"/>
              <wire x1="-15.24" y1="27.94" x2="-15.24" y2="-25.4" width="0.254" layer="94"/>
              <pin name="1_GP0" x="-20.32" y="25.4" length="middle" rot="R0"/>
              <pin name="2_GP1" x="-20.32" y="22.86" length="middle" rot="R0"/>
              <pin name="3_GND" x="-20.32" y="20.32" length="middle" rot="R0"/>
              <pin name="4_GP2" x="-20.32" y="17.78" length="middle" rot="R0"/>
              <pin name="5_GP3" x="-20.32" y="15.24" length="middle" rot="R0"/>
              <pin name="6_GP4" x="-20.32" y="12.7" length="middle" rot="R0"/>
              <pin name="7_GP5" x="-20.32" y="10.16" length="middle" rot="R0"/>
              <pin name="8_GND" x="-20.32" y="7.62" length="middle" rot="R0"/>
              <pin name="9_GP6" x="-20.32" y="5.08" length="middle" rot="R0"/>
              <pin name="10_GP7" x="-20.32" y="2.54" length="middle" rot="R0"/>
              <pin name="11_GP8" x="-20.32" y="0.0" length="middle" rot="R0"/>
              <pin name="12_GP9" x="-20.32" y="-2.54" length="middle" rot="R0"/>
              <pin name="13_GND" x="-20.32" y="-5.08" length="middle" rot="R0"/>
              <pin name="14_GP10" x="-20.32" y="-7.62" length="middle" rot="R0"/>
              <pin name="15_GP11" x="-20.32" y="-10.16" length="middle" rot="R0"/>
              <pin name="16_GP12" x="-20.32" y="-12.7" length="middle" rot="R0"/>
              <pin name="17_GP13" x="-20.32" y="-15.24" length="middle" rot="R0"/>
              <pin name="18_GND" x="-20.32" y="-17.78" length="middle" rot="R0"/>
              <pin name="19_GP14" x="-20.32" y="-20.32" length="middle" rot="R0"/>
              <pin name="20_GP15" x="-20.32" y="-22.86" length="middle" rot="R0"/>
              <pin name="40_VBUS" x="20.32" y="25.4" length="middle" rot="R180"/>
              <pin name="39_VSYS" x="20.32" y="22.86" length="middle" rot="R180"/>
              <pin name="38_GND" x="20.32" y="20.32" length="middle" rot="R180"/>
              <pin name="37_3V3_EN" x="20.32" y="17.78" length="middle" rot="R180"/>
              <pin name="36_3V3(OUT)" x="20.32" y="15.24" length="middle" rot="R180"/>
              <pin name="35_ADC_VREF" x="20.32" y="12.7" length="middle" rot="R180"/>
              <pin name="34_GP28" x="20.32" y="10.16" length="middle" rot="R180"/>
              <pin name="33_AGND" x="20.32" y="7.62" length="middle" rot="R180"/>
              <pin name="32_GP27" x="20.32" y="5.08" length="middle" rot="R180"/>
              <pin name="31_GP26" x="20.32" y="2.54" length="middle" rot="R180"/>
              <pin name="30_RUN" x="20.32" y="0.0" length="middle" rot="R180"/>
              <pin name="29_GP22" x="20.32" y="-2.54" length="middle" rot="R180"/>
              <pin name="28_GND" x="20.32" y="-5.08" length="middle" rot="R180"/>
              <pin name="27_GP21" x="20.32" y="-7.62" length="middle" rot="R180"/>
              <pin name="26_GP20" x="20.32" y="-10.16" length="middle" rot="R180"/>
              <pin name="25_GP19" x="20.32" y="-12.7" length="middle" rot="R180"/>
              <pin name="24_GP18" x="20.32" y="-15.24" length="middle" rot="R180"/>
              <pin name="23_GND" x="20.32" y="-17.78" length="middle" rot="R180"/>
              <pin name="22_GP17" x="20.32" y="-20.32" length="middle" rot="R180"/>
              <pin name="21_GP16" x="20.32" y="-22.86" length="middle" rot="R180"/>
              <text x="-15.24" y="29.464" size="1.778" layer="95">&gt;NAME</text>
              <text x="-15.24" y="-28.956" size="1.778" layer="96">&gt;VALUE</text>
            </symbol>
            <symbol name="BSS138_4CH">
              <wire x1="-12.7" y1="-20.32" x2="12.7" y2="-20.32" width="0.254" layer="94"/>
              <wire x1="12.7" y1="-20.32" x2="12.7" y2="19.05" width="0.254" layer="94"/>
              <wire x1="12.7" y1="19.05" x2="-12.7" y2="19.05" width="0.254" layer="94"/>
              <wire x1="-12.7" y1="19.05" x2="-12.7" y2="-20.32" width="0.254" layer="94"/>
              <pin name="LV1" x="-17.78" y="15.24" length="middle" rot="R0"/>
              <pin name="LV2" x="-17.78" y="10.16" length="middle" rot="R0"/>
              <pin name="LV" x="-17.78" y="2.54" length="middle" rot="R0"/>
              <pin name="GND_LV" x="-17.78" y="-5.08" length="middle" rot="R0"/>
              <pin name="LV3" x="-17.78" y="-12.7" length="middle" rot="R0"/>
              <pin name="LV4" x="-17.78" y="-17.78" length="middle" rot="R0"/>
              <pin name="HV1" x="17.78" y="15.24" length="middle" rot="R180"/>
              <pin name="HV2" x="17.78" y="10.16" length="middle" rot="R180"/>
              <pin name="HV" x="17.78" y="2.54" length="middle" rot="R180"/>
              <pin name="GND_HV" x="17.78" y="-5.08" length="middle" rot="R180"/>
              <pin name="HV3" x="17.78" y="-12.7" length="middle" rot="R180"/>
              <pin name="HV4" x="17.78" y="-17.78" length="middle" rot="R180"/>
              <text x="-12.7" y="20.574" size="1.778" layer="95">&gt;NAME</text>
              <text x="-12.7" y="-23.876" size="1.778" layer="96">&gt;VALUE</text>
            </symbol>
            <symbol name="USB_A_HOST">
              <wire x1="-10.16" y1="-15.24" x2="7.62" y2="-15.24" width="0.254" layer="94"/>
              <wire x1="7.62" y1="-15.24" x2="7.62" y2="13.97" width="0.254" layer="94"/>
              <wire x1="7.62" y1="13.97" x2="-10.16" y2="13.97" width="0.254" layer="94"/>
              <wire x1="-10.16" y1="13.97" x2="-10.16" y2="-15.24" width="0.254" layer="94"/>
              <pin name="VBUS" x="12.7" y="10.16" length="middle" rot="R180"/>
              <pin name="D+" x="12.7" y="0.0" length="middle" rot="R180"/>
              <pin name="D-" x="12.7" y="-7.62" length="middle" rot="R180"/>
              <pin name="GND" x="12.7" y="-12.7" length="middle" rot="R180"/>
              <text x="-10.16" y="15.494" size="1.778" layer="95">&gt;NAME</text>
              <text x="-10.16" y="-18.796" size="1.778" layer="96">&gt;VALUE</text>
            </symbol>
            <symbol name="SYNAPTICS_FFC6">
              <wire x1="-10.16" y1="-11.43" x2="17.78" y2="-11.43" width="0.254" layer="94"/>
              <wire x1="17.78" y1="-11.43" x2="17.78" y2="21.59" width="0.254" layer="94"/>
              <wire x1="17.78" y1="21.59" x2="-10.16" y2="21.59" width="0.254" layer="94"/>
              <wire x1="-10.16" y1="21.59" x2="-10.16" y2="-11.43" width="0.254" layer="94"/>
              <pin name="GND" x="-15.24" y="17.78" length="middle" rot="R0"/>
              <pin name="CLK" x="-15.24" y="12.7" length="middle" rot="R0"/>
              <pin name="NC1" x="-15.24" y="7.62" length="middle" rot="R0"/>
              <pin name="DATA" x="-15.24" y="2.54" length="middle" rot="R0"/>
              <pin name="NC2" x="-15.24" y="-2.54" length="middle" rot="R0"/>
              <pin name="VCC" x="-15.24" y="-7.62" length="middle" rot="R0"/>
              <text x="-10.16" y="23.114" size="1.778" layer="95">&gt;NAME</text>
              <text x="-10.16" y="-14.986" size="1.778" layer="96">&gt;VALUE</text>
            </symbol>
            <symbol name="R_US">
              <wire x1="-2.54" y1="-0.889" x2="2.54" y2="-0.889" width="0.254" layer="94"/>
              <wire x1="2.54" y1="-0.889" x2="2.54" y2="0.889" width="0.254" layer="94"/>
              <wire x1="2.54" y1="0.889" x2="-2.54" y2="0.889" width="0.254" layer="94"/>
              <wire x1="-2.54" y1="0.889" x2="-2.54" y2="-0.889" width="0.254" layer="94"/>
              <pin name="1" x="-5.08" y="0" visible="off" length="short" direction="pas" rot="R0"/>
              <pin name="2" x="5.08" y="0" visible="off" length="short" direction="pas" rot="R180"/>
              <text x="-3.048" y="1.524" size="1.27" layer="95">&gt;NAME</text>
              <text x="-3.048" y="-2.794" size="1.27" layer="96">&gt;VALUE</text>
            </symbol>
            <symbol name="+5V">
              <wire x1="0" y1="0" x2="0" y2="1.778" width="0.254" layer="94"/>
              <wire x1="-1.524" y1="1.778" x2="1.524" y2="1.778" width="0.254" layer="94"/>
              <pin name="+5V" x="0" y="0" visible="off" length="point" direction="sup" rot="R90"/>
              <text x="-2.286" y="2.54" size="1.524" layer="96">&gt;VALUE</text>
            </symbol>
            <symbol name="+3V3">
              <wire x1="0" y1="0" x2="0" y2="1.778" width="0.254" layer="94"/>
              <wire x1="-1.524" y1="1.778" x2="1.524" y2="1.778" width="0.254" layer="94"/>
              <pin name="+3V3" x="0" y="0" visible="off" length="point" direction="sup" rot="R90"/>
              <text x="-2.286" y="2.54" size="1.524" layer="96">&gt;VALUE</text>
            </symbol>
            <symbol name="GND">
              <wire x1="0.0" y1="0.0" x2="0.0" y2="-1.524" width="0.254" layer="94"/>
              <wire x1="-1.778" y1="-1.524" x2="1.778" y2="-1.524" width="0.254" layer="94"/>
              <wire x1="-1.016" y1="-2.286" x2="1.016" y2="-2.286" width="0.254" layer="94"/>
              <wire x1="-0.381" y1="-3.048" x2="0.381" y2="-3.048" width="0.254" layer="94"/>
              <pin name="GND" x="0" y="0" visible="off" length="point" direction="sup" rot="R270"/>
              <text x="-2.286" y="-5.08" size="1.27" layer="96">&gt;VALUE</text>
            </symbol>
          </symbols>
          <devicesets>
            <deviceset name="RPI_PICO" prefix="U" uservalue="yes">
              <gates>
                <gate name="G$1" symbol="RPI_PICO" x="0" y="0"/>
              </gates>
              <devices>
                <device name="" package="RPI_PICO_DIP40">
                  <connects>
                    <connect gate="G$1" pin="1_GP0" pad="1"/>
                    <connect gate="G$1" pin="2_GP1" pad="2"/>
                    <connect gate="G$1" pin="3_GND" pad="3"/>
                    <connect gate="G$1" pin="4_GP2" pad="4"/>
                    <connect gate="G$1" pin="5_GP3" pad="5"/>
                    <connect gate="G$1" pin="6_GP4" pad="6"/>
                    <connect gate="G$1" pin="7_GP5" pad="7"/>
                    <connect gate="G$1" pin="8_GND" pad="8"/>
                    <connect gate="G$1" pin="9_GP6" pad="9"/>
                    <connect gate="G$1" pin="10_GP7" pad="10"/>
                    <connect gate="G$1" pin="11_GP8" pad="11"/>
                    <connect gate="G$1" pin="12_GP9" pad="12"/>
                    <connect gate="G$1" pin="13_GND" pad="13"/>
                    <connect gate="G$1" pin="14_GP10" pad="14"/>
                    <connect gate="G$1" pin="15_GP11" pad="15"/>
                    <connect gate="G$1" pin="16_GP12" pad="16"/>
                    <connect gate="G$1" pin="17_GP13" pad="17"/>
                    <connect gate="G$1" pin="18_GND" pad="18"/>
                    <connect gate="G$1" pin="19_GP14" pad="19"/>
                    <connect gate="G$1" pin="20_GP15" pad="20"/>
                    <connect gate="G$1" pin="40_VBUS" pad="40"/>
                    <connect gate="G$1" pin="39_VSYS" pad="39"/>
                    <connect gate="G$1" pin="38_GND" pad="38"/>
                    <connect gate="G$1" pin="37_3V3_EN" pad="37"/>
                    <connect gate="G$1" pin="36_3V3(OUT)" pad="36"/>
                    <connect gate="G$1" pin="35_ADC_VREF" pad="35"/>
                    <connect gate="G$1" pin="34_GP28" pad="34"/>
                    <connect gate="G$1" pin="33_AGND" pad="33"/>
                    <connect gate="G$1" pin="32_GP27" pad="32"/>
                    <connect gate="G$1" pin="31_GP26" pad="31"/>
                    <connect gate="G$1" pin="30_RUN" pad="30"/>
                    <connect gate="G$1" pin="29_GP22" pad="29"/>
                    <connect gate="G$1" pin="28_GND" pad="28"/>
                    <connect gate="G$1" pin="27_GP21" pad="27"/>
                    <connect gate="G$1" pin="26_GP20" pad="26"/>
                    <connect gate="G$1" pin="25_GP19" pad="25"/>
                    <connect gate="G$1" pin="24_GP18" pad="24"/>
                    <connect gate="G$1" pin="23_GND" pad="23"/>
                    <connect gate="G$1" pin="22_GP17" pad="22"/>
                    <connect gate="G$1" pin="21_GP16" pad="21"/>
                  </connects>
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
            <deviceset name="BSS138_4CH" prefix="U" uservalue="yes">
              <gates>
                <gate name="G$1" symbol="BSS138_4CH" x="0" y="0"/>
              </gates>
              <devices>
                <device name="" package="BSS138_MOD12">
                  <connects>
                    <connect gate="G$1" pin="LV1" pad="1"/>
                    <connect gate="G$1" pin="LV2" pad="2"/>
                    <connect gate="G$1" pin="LV" pad="3"/>
                    <connect gate="G$1" pin="GND_LV" pad="4"/>
                    <connect gate="G$1" pin="LV3" pad="5"/>
                    <connect gate="G$1" pin="LV4" pad="6"/>
                    <connect gate="G$1" pin="HV1" pad="12"/>
                    <connect gate="G$1" pin="HV2" pad="11"/>
                    <connect gate="G$1" pin="HV" pad="10"/>
                    <connect gate="G$1" pin="GND_HV" pad="9"/>
                    <connect gate="G$1" pin="HV3" pad="8"/>
                    <connect gate="G$1" pin="HV4" pad="7"/>
                  </connects>
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
            <deviceset name="USB_A_HOST" prefix="J" uservalue="yes">
              <gates>
                <gate name="G$1" symbol="USB_A_HOST" x="0" y="0"/>
              </gates>
              <devices>
                <device name="" package="USB_A_HOST_4P">
                  <connects>
                    <connect gate="G$1" pin="VBUS" pad="1"/>
                    <connect gate="G$1" pin="D+" pad="3"/>
                    <connect gate="G$1" pin="D-" pad="2"/>
                    <connect gate="G$1" pin="GND" pad="4"/>
                  </connects>
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
            <deviceset name="SYNAPTICS_FFC6" prefix="J" uservalue="yes">
              <gates>
                <gate name="G$1" symbol="SYNAPTICS_FFC6" x="0" y="0"/>
              </gates>
              <devices>
                <device name="" package="FFC_6PIN">
                  <connects>
                    <connect gate="G$1" pin="GND" pad="1"/>
                    <connect gate="G$1" pin="CLK" pad="2"/>
                    <connect gate="G$1" pin="NC1" pad="3"/>
                    <connect gate="G$1" pin="DATA" pad="4"/>
                    <connect gate="G$1" pin="NC2" pad="5"/>
                    <connect gate="G$1" pin="VCC" pad="6"/>
                  </connects>
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
            <deviceset name="R_US" prefix="R" uservalue="yes">
              <gates>
                <gate name="G$1" symbol="R_US" x="0" y="0"/>
              </gates>
              <devices>
                <device name="" package="AXIAL_R">
                  <connects>
                    <connect gate="G$1" pin="1" pad="1"/>
                    <connect gate="G$1" pin="2" pad="2"/>
                  </connects>
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
            <deviceset name="+5V" prefix="SUPPLY" uservalue="no">
              <gates>
                <gate name="G$1" symbol="+5V" x="0" y="0"/>
              </gates>
              <devices>
                <device name="">
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
            <deviceset name="+3V3" prefix="SUPPLY" uservalue="no">
              <gates>
                <gate name="G$1" symbol="+3V3" x="0" y="0"/>
              </gates>
              <devices>
                <device name="">
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
            <deviceset name="GND" prefix="SUPPLY" uservalue="no">
              <gates>
                <gate name="G$1" symbol="GND" x="0" y="0"/>
              </gates>
              <devices>
                <device name="">
                  <technologies>
                    <technology name=""/>
                  </technologies>
                </device>
              </devices>
            </deviceset>
          </devicesets>
        </library>
      </libraries>
      <attributes/>
      <variantdefs/>
      <classes>
        <class number="0" name="default" width="0" drill="0"/>
      </classes>
      <parts>
        <part name="U1" library="ps2-usb-bridge" deviceset="RPI_PICO" device="" value="Raspberry Pi Pico (RP2040)"/>
        <part name="U2" library="ps2-usb-bridge" deviceset="BSS138_4CH" device="" value="BSS138 4-Ch Level Shifter"/>
        <part name="J1" library="ps2-usb-bridge" deviceset="USB_A_HOST" device="" value="USB-A Host (Keyboard)"/>
        <part name="J2" library="ps2-usb-bridge" deviceset="SYNAPTICS_FFC6" device="" value="Synaptics 000743-02RevA"/>
        <part name="R1" library="ps2-usb-bridge" deviceset="R_US" device="" value="22"/>
        <part name="R2" library="ps2-usb-bridge" deviceset="R_US" device="" value="22"/>
        <part name="PWR1" library="ps2-usb-bridge" deviceset="+5V" device=""/>
        <part name="PWR2" library="ps2-usb-bridge" deviceset="+5V" device=""/>
        <part name="PWR3" library="ps2-usb-bridge" deviceset="+5V" device=""/>
        <part name="PWR4" library="ps2-usb-bridge" deviceset="+5V" device=""/>
        <part name="PWR5" library="ps2-usb-bridge" deviceset="+3V3" device=""/>
        <part name="PWR6" library="ps2-usb-bridge" deviceset="+3V3" device=""/>
        <part name="GND1" library="ps2-usb-bridge" deviceset="GND" device=""/>
        <part name="GND2" library="ps2-usb-bridge" deviceset="GND" device=""/>
        <part name="GND3" library="ps2-usb-bridge" deviceset="GND" device=""/>
        <part name="GND4" library="ps2-usb-bridge" deviceset="GND" device=""/>
        <part name="GND5" library="ps2-usb-bridge" deviceset="GND" device=""/>
        <part name="GND6" library="ps2-usb-bridge" deviceset="GND" device=""/>
        <part name="GND7" library="ps2-usb-bridge" deviceset="GND" device=""/>
      </parts>
      <sheets>
        <sheet>
          <plain>
            <wire x1="5.08" y1="30.48" x2="256.54" y2="30.48" width="0.4064" layer="94"/>
            <wire x1="256.54" y1="30.48" x2="256.54" y2="152.4" width="0.4064" layer="94"/>
            <wire x1="256.54" y1="152.4" x2="5.08" y2="152.4" width="0.4064" layer="94"/>
            <wire x1="5.08" y1="152.4" x2="5.08" y2="30.48" width="0.4064" layer="94"/>
            <text x="10.16" y="144.78" size="3.048" layer="94">PS2-USB HID Bridge (RP2040 + Synaptics PS/2 + USB Host Keyboard)</text>
            <text x="10.16" y="35.56" size="1.778" layer="97">NOTES: 1) USB Device (Composite HID) uses Pico native micro-USB.  2) BSS138 module includes 10k pull-ups on LV/HV.  3) R1/R2 = 22 Ohm series on PIO-USB D+/D-.</text>
          </plain>
          <instances>
            <instance part="U1" gate="G$1" x="96.52" y="96.52"/>
            <instance part="U2" gate="G$1" x="165.1" y="86.36"/>
            <instance part="J1" gate="G$1" x="25.4" y="76.2"/>
            <instance part="J2" gate="G$1" x="226.06" y="88.9"/>
            <instance part="R1" gate="G$1" x="53.34" y="76.2"/>
            <instance part="R2" gate="G$1" x="53.34" y="68.58"/>
            <instance part="PWR1" gate="G$1" x="124.46" y="127.0" rot="R0"/>
            <instance part="PWR2" gate="G$1" x="45.72" y="91.44" rot="R0"/>
            <instance part="PWR3" gate="G$1" x="190.5" y="91.44" rot="R0"/>
            <instance part="PWR4" gate="G$1" x="203.2" y="83.82" rot="R0"/>
            <instance part="PWR5" gate="G$1" x="127.0" y="111.76" rot="R0"/>
            <instance part="PWR6" gate="G$1" x="142.24" y="91.44" rot="R0"/>
            <instance part="GND1" gate="G$1" x="142.24" y="114.3" rot="R0"/>
            <instance part="GND2" gate="G$1" x="124.46" y="86.36" rot="R0"/>
            <instance part="GND3" gate="G$1" x="63.5" y="86.36" rot="R0"/>
            <instance part="GND4" gate="G$1" x="45.72" y="60.96" rot="R0"/>
            <instance part="GND5" gate="G$1" x="142.24" y="76.2" rot="R0"/>
            <instance part="GND6" gate="G$1" x="190.5" y="78.74" rot="R0"/>
            <instance part="GND7" gate="G$1" x="200.66" y="111.76" rot="R0"/>
          </instances>
          <busses/>
          <nets>
            <net name="+5V" class="0">
              <segment>
                <pinref part="U1" gate="G$1" pin="40_VBUS"/>
                <pinref part="PWR1" gate="G$1" pin="+5V"/>
                <pinref part="J1" gate="G$1" pin="VBUS"/>
                <pinref part="PWR2" gate="G$1" pin="+5V"/>
                <pinref part="U2" gate="G$1" pin="HV"/>
                <pinref part="PWR3" gate="G$1" pin="+5V"/>
                <pinref part="J2" gate="G$1" pin="VCC"/>
                <pinref part="PWR4" gate="G$1" pin="+5V"/>
                <wire x1="116.84" y1="121.92" x2="124.46" y2="121.92" width="0.1524" layer="91"/>
                <wire x1="124.46" y1="121.92" x2="124.46" y2="127.0" width="0.1524" layer="91"/>
                <wire x1="38.1" y1="86.36" x2="45.72" y2="86.36" width="0.1524" layer="91"/>
                <wire x1="45.72" y1="86.36" x2="45.72" y2="91.44" width="0.1524" layer="91"/>
                <wire x1="182.88" y1="88.9" x2="190.5" y2="88.9" width="0.1524" layer="91"/>
                <wire x1="190.5" y1="88.9" x2="190.5" y2="91.44" width="0.1524" layer="91"/>
                <wire x1="210.82" y1="81.28" x2="203.2" y2="81.28" width="0.1524" layer="91"/>
                <wire x1="203.2" y1="81.28" x2="203.2" y2="83.82" width="0.1524" layer="91"/>
              </segment>
            </net>
            <net name="+3V3" class="0">
              <segment>
                <pinref part="U1" gate="G$1" pin="36_3V3(OUT)"/>
                <pinref part="PWR5" gate="G$1" pin="+3V3"/>
                <pinref part="U2" gate="G$1" pin="LV"/>
                <pinref part="PWR6" gate="G$1" pin="+3V3"/>
                <wire x1="116.84" y1="111.76" x2="127.0" y2="111.76" width="0.1524" layer="91"/>
                <wire x1="147.32" y1="88.9" x2="142.24" y2="88.9" width="0.1524" layer="91"/>
                <wire x1="142.24" y1="88.9" x2="142.24" y2="91.44" width="0.1524" layer="91"/>
              </segment>
            </net>
            <net name="GND" class="0">
              <segment>
                <pinref part="U1" gate="G$1" pin="38_GND"/>
                <pinref part="GND1" gate="G$1" pin="GND"/>
                <pinref part="U1" gate="G$1" pin="23_GND"/>
                <pinref part="GND2" gate="G$1" pin="GND"/>
                <pinref part="U1" gate="G$1" pin="18_GND"/>
                <pinref part="GND3" gate="G$1" pin="GND"/>
                <pinref part="J1" gate="G$1" pin="GND"/>
                <pinref part="GND4" gate="G$1" pin="GND"/>
                <pinref part="U2" gate="G$1" pin="GND_LV"/>
                <pinref part="GND5" gate="G$1" pin="GND"/>
                <pinref part="U2" gate="G$1" pin="GND_HV"/>
                <pinref part="GND6" gate="G$1" pin="GND"/>
                <pinref part="J2" gate="G$1" pin="GND"/>
                <pinref part="GND7" gate="G$1" pin="GND"/>
                <wire x1="116.84" y1="116.84" x2="142.24" y2="116.84" width="0.1524" layer="91"/>
                <wire x1="142.24" y1="116.84" x2="142.24" y2="114.3" width="0.1524" layer="91"/>
                <wire x1="116.84" y1="78.74" x2="119.38" y2="78.74" width="0.1524" layer="91"/>
                <wire x1="119.38" y1="78.74" x2="119.38" y2="86.36" width="0.1524" layer="91"/>
                <wire x1="119.38" y1="86.36" x2="124.46" y2="86.36" width="0.1524" layer="91"/>
                <wire x1="76.2" y1="78.74" x2="68.58" y2="78.74" width="0.1524" layer="91"/>
                <wire x1="68.58" y1="78.74" x2="68.58" y2="86.36" width="0.1524" layer="91"/>
                <wire x1="68.58" y1="86.36" x2="63.5" y2="86.36" width="0.1524" layer="91"/>
                <wire x1="38.1" y1="63.5" x2="45.72" y2="63.5" width="0.1524" layer="91"/>
                <wire x1="45.72" y1="63.5" x2="45.72" y2="60.96" width="0.1524" layer="91"/>
                <wire x1="147.32" y1="81.28" x2="142.24" y2="81.28" width="0.1524" layer="91"/>
                <wire x1="142.24" y1="81.28" x2="142.24" y2="76.2" width="0.1524" layer="91"/>
                <wire x1="182.88" y1="81.28" x2="190.5" y2="81.28" width="0.1524" layer="91"/>
                <wire x1="190.5" y1="81.28" x2="190.5" y2="78.74" width="0.1524" layer="91"/>
                <wire x1="210.82" y1="106.68" x2="205.74" y2="106.68" width="0.1524" layer="91"/>
                <wire x1="205.74" y1="106.68" x2="205.74" y2="111.76" width="0.1524" layer="91"/>
                <wire x1="205.74" y1="111.76" x2="200.66" y2="111.76" width="0.1524" layer="91"/>
              </segment>
            </net>
            <net name="USB_DP_MCU" class="0">
              <segment>
                <pinref part="U1" gate="G$1" pin="19_GP14"/>
                <pinref part="R1" gate="G$1" pin="2"/>
                <wire x1="76.2" y1="76.2" x2="58.42" y2="76.2" width="0.1524" layer="91"/>
                <label x="60.96" y="76.962" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
            <net name="USB_DP" class="0">
              <segment>
                <pinref part="R1" gate="G$1" pin="1"/>
                <pinref part="J1" gate="G$1" pin="D+"/>
                <wire x1="48.26" y1="76.2" x2="38.1" y2="76.2" width="0.1524" layer="91"/>
                <label x="39.37" y="76.962" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
            <net name="USB_DM_MCU" class="0">
              <segment>
                <pinref part="U1" gate="G$1" pin="20_GP15"/>
                <pinref part="R2" gate="G$1" pin="2"/>
                <wire x1="76.2" y1="73.66" x2="68.58" y2="73.66" width="0.1524" layer="91"/>
                <wire x1="68.58" y1="73.66" x2="68.58" y2="68.58" width="0.1524" layer="91"/>
                <wire x1="68.58" y1="68.58" x2="58.42" y2="68.58" width="0.1524" layer="91"/>
                <label x="59.69" y="66.548" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
            <net name="USB_DM" class="0">
              <segment>
                <pinref part="R2" gate="G$1" pin="1"/>
                <pinref part="J1" gate="G$1" pin="D-"/>
                <wire x1="48.26" y1="68.58" x2="38.1" y2="68.58" width="0.1524" layer="91"/>
                <label x="39.37" y="69.342" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
            <net name="PS2_CLK_3V3" class="0">
              <segment>
                <pinref part="U1" gate="G$1" pin="21_GP16"/>
                <pinref part="U2" gate="G$1" pin="LV1"/>
                <wire x1="116.84" y1="73.66" x2="134.62" y2="73.66" width="0.1524" layer="91"/>
                <wire x1="134.62" y1="73.66" x2="134.62" y2="101.6" width="0.1524" layer="91"/>
                <wire x1="134.62" y1="101.6" x2="147.32" y2="101.6" width="0.1524" layer="91"/>
                <label x="135.89" y="102.362" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
            <net name="PS2_DATA_3V3" class="0">
              <segment>
                <pinref part="U1" gate="G$1" pin="22_GP17"/>
                <pinref part="U2" gate="G$1" pin="LV2"/>
                <wire x1="116.84" y1="76.2" x2="129.54" y2="76.2" width="0.1524" layer="91"/>
                <wire x1="129.54" y1="76.2" x2="129.54" y2="96.52" width="0.1524" layer="91"/>
                <wire x1="129.54" y1="96.52" x2="147.32" y2="96.52" width="0.1524" layer="91"/>
                <label x="135.89" y="97.282" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
            <net name="PS2_CLK_5V" class="0">
              <segment>
                <pinref part="U2" gate="G$1" pin="HV1"/>
                <pinref part="J2" gate="G$1" pin="CLK"/>
                <wire x1="182.88" y1="101.6" x2="210.82" y2="101.6" width="0.1524" layer="91"/>
                <label x="187.96" y="102.362" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
            <net name="PS2_DATA_5V" class="0">
              <segment>
                <pinref part="U2" gate="G$1" pin="HV2"/>
                <pinref part="J2" gate="G$1" pin="DATA"/>
                <wire x1="182.88" y1="96.52" x2="198.12" y2="96.52" width="0.1524" layer="91"/>
                <wire x1="198.12" y1="96.52" x2="198.12" y2="91.44" width="0.1524" layer="91"/>
                <wire x1="198.12" y1="91.44" x2="210.82" y2="91.44" width="0.1524" layer="91"/>
                <label x="185.42" y="97.282" size="1.524" layer="95" rot="R0"/>
              </segment>
            </net>
          </nets>
        </sheet>
      </sheets>
    </schematic>
  </drawing>
</eagle>
