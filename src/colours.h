# pragma once

//Basic Colors - Use TFT_eSPI built-in definitions to avoid conflicts
// TFT_eSPI provides all basic colors, so we don't redefine them here
#ifndef TFT_DARKRED
  #define TFT_DARKRED        0x3800
#endif
#ifndef TFT_DARKERRED
	#define TFT_DARKERRED        0x1800
#endif
#ifndef SPLASHCOLOR 
    #define SPLASHCOLOR     TFT_YELLOW  
#endif
#ifndef YELLOW      
    #define YELLOW	        TFT_YELLOW  
#endif
#ifndef WHITE       
    #define WHITE	        TFT_WHITE  
#endif
#ifndef BLACK       
    #define BLACK	        TFT_BLACK  
#endif
#ifndef RED         
    #define RED		        TFT_RED  
#endif
#ifndef GREEN       
    #define GREEN	        TFT_GREEN  
#endif
#ifndef BLUE        
    #define BLUE	        TFT_BLUE  
#endif
#ifndef CYAN        
    #define CYAN		    TFT_CYAN  
#endif
#ifndef BRIGHT_RED  
    #define BRIGHT_RED	    TFT_RED	  
#endif
#ifndef GRAY1       
    #define GRAY1		    TFT_DARKGREY    
#endif
#ifndef GRAY2       
    #define GRAY2		    TFT_LIGHTGREY    
#endif

#ifndef TFT_DARKRED              
    #define TFT_DARKRED	        0x3800  
#endif
#ifndef TFT_DARKERRED            
    #define TFT_DARKERRED	        0x1800  
#endif
#ifndef TFT_AliceBlue            
    #define TFT_AliceBlue          0xF7DF 
#endif  //  #F0F8FF
#ifndef TFT_AntiqueWhite         
    #define RGB565_AntiqueWhite    0xFF5A 
#endif          //  #FAEBD7
#ifndef TFT_Aqua 
    #define TFT_Aqua                    0x07FF 
#endif                     //  #00FFFF
#ifndef TFT_AquaMarine 
    #define TFT_AquaMarine              0x7FFA 
#endif               //  #7FFFD4
#ifndef TFT_Azure 
    #define TFT_Azure                   0xF7FF 
#endif                    //  #F0FFFF
#ifndef TFT_Beige 
    #define TFT_Beige                   0xF7BB 
#endif            //  #F5F5DC
#ifndef TFT_Bisque 
    #define TFT_Bisque                  0xFF38 
#endif           //  #FFE4C4
#ifndef TFT_BlanchedAlmond 
    #define TFT_BlanchedAlmond          0xFF59 
#endif   //  #FFEBCD
#ifndef TFT_Blue 
    #define TFT_Blue                    0x001F 
#endif             //  #0000FF
#ifndef TFT_BlueViolet 
    #define TFT_BlueViolet              0x895C 
#endif       //  #8A2BE2
#ifndef TFT_Brown 
    #define TFT_Brown                   0xA145 
#endif            //  #A52A2A
#ifndef TFT_Burlywood 
    #define TFT_Burlywood               0xDDD0 
#endif        //  #DEB887
#ifndef TFT_CadetBlue 
    #define TFT_CadetBlue               0x5CF4 
#endif        //  #5F9EA0
#ifndef TFT_Chartreuse 
    #define TFT_Chartreuse              0x7FE0 
#endif       //  #7FFF00
#ifndef TFT_CHOCOLATE 
    #define TFT_CHOCOLATE               0xD343 
#endif        //  #D2691E
#ifndef TFT_Coral 
    #define TFT_Coral                   0xFBEA 
#endif            //  #FF7F50
#ifndef TFT_CornFlowerBlue 
    #define TFT_CornFlowerBlue          0x64BD 
#endif   //  #6495ED
#ifndef TFT_Cornsilk 
    #define TFT_Cornsilk                0xFFDB 
#endif         //  #FFF8DC
#ifndef TFT_Crimson 
    #define TFT_Crimson                 0xD8A7 
#endif          //  #DC143C
#ifndef TFT_Cyan 
    #define TFT_Cyan                    0x07FF 
#endif             //  #00FFFF
#ifndef TFT_DarkBlue 
    #define TFT_DarkBlue                0x0011 
#endif         //  #00008B
#ifndef TFT_DarkCyan 
    #define TFT_DarkCyan                0x0451 
#endif        //  #008B8B
#ifndef TFT_DarkGoldenRod 
    #define TFT_DarkGoldenRod           0xBC21 
#endif        //  #B8860B
#ifndef TFT_DarkGray 
    #define TFT_DarkGray                0xAD55 
#endif        //  #A9A9A9
#ifndef TFT_DarkGreen 
    #define TFT_DarkGreen               0x0320 
#endif        //  #006400
#ifndef TFT_DarkKhaki 
    #define TFT_DarkKhaki               0xBDAD 
#endif        //  #BDB76B
#ifndef TFT_DarkMagenta 
    #define TFT_DarkMagenta             0x8811 
#endif        //  #8B008B
#ifndef TFT_DarkOliveGreen 
    #define TFT_DarkOliveGreen          0x5345 
#endif        //  #556B2F
#ifndef TFT_DarkOrange 
    #define TFT_DarkOrange              0xFC60 
#endif        //  #FF8C00
#ifndef TFT_DarkOrchid 
    #define TFT_DarkOrchid              0x9999 
#endif        //  #9932CC
#ifndef TFT_DarkRed 
    #define TFT_DarkRed                 0x8800 
#endif        //  #8B0000
#ifndef TFT_DarkSalmon 
    #define TFT_DarkSalmon              0xECAF 
#endif        //  #E9967A
#ifndef TFT_DarkSeaGreen 
    #define TFT_DarkSeaGreen            0x8DF1 
#endif        //  #8FBC8F
#ifndef TFT_DarkSlateBlue 
    #define TFT_DarkSlateBlue           0x49F1 
#endif        //  #483D8B
#ifndef TFT_DarkSlateGray 
    #define TFT_DarkSlateGray           0x2A69 
#endif        //  #2F4F4F
#ifndef TFT_DarkTurquoise 
    #define TFT_DarkTurquoise           0x067A 
#endif        //  #00CED1
#ifndef TFT_DarkVuilet 
    #define TFT_DarkVuilet              0x901A 
#endif        //  #9400D3
#ifndef TFT_DeepPink 
    #define TFT_DeepPink                0xF8B2 
#endif        //  #FF1493
#ifndef TFT_DeepSkyBlue 
    #define TFT_DeepSkyBlue             0x05FF 
#endif        //  #00BFFF
#ifndef TFT_DimGray 
    #define TFT_DimGray                 0x6B4D 
#endif        //  #696969
#ifndef TFT_DodgerBlue 
    #define TFT_DodgerBlue              0x1C9F 
#endif        //  #1E90FF
#ifndef TFT_FireBrick 
    #define TFT_FireBrick               0xB104 
#endif        //  #B22222
#ifndef TFT_FloralWhite 
    #define TFT_FloralWhite             0xFFDE 
#endif        //  #FFFAF0
#ifndef TFT_ForestGreen 
    #define TFT_ForestGreen             0x2444 
#endif        //  #228B22
#ifndef TFT_Fuchsia 
    #define TFT_Fuchsia                 0xF81F 
#endif        //  #FF00FF
#ifndef TFT_Gainsboro 
    #define TFT_Gainsboro               0xDEFB 
#endif        //  #DCDCDC
#ifndef TFT_GhostWhite 
    #define TFT_GhostWhite              0xFFDF 
#endif        //  #F8F8FF
#ifndef TFT_Gold 
    #define TFT_Gold                    0xFEA0 
#endif        //  #FFD700
#ifndef TFT_GoldenRod 
    #define TFT_GoldenRod               0xDD24 
#endif        //  #DAA520
#ifndef TFT_Gray 
    #define TFT_Gray                    0x8410 
#endif        //  #808080
#ifndef TFT_Green 
    #define TFT_Green                   0x0400 
#endif        //  #008000
#ifndef TFT_GreenYellow 
    #define TFT_GreenYellow             0xAFE5 
#endif        //  #ADFF2F
#ifndef TFT_HoneyDew 
    #define TFT_HoneyDew                0xF7FE 
#endif        //  #F0FFF0
#ifndef TFT_HotPink 
    #define TFT_HotPink                 0xFB56 
#endif        //  #FF69B4
#ifndef TFT_IndianRed 
    #define TFT_IndianRed               0xCAEB 
#endif        //  #CD5C5C
#ifndef TFT_Indigo 
    #define TFT_Indigo                  0x4810 
#endif        //  #4B0082	
#ifndef TFT_Ivory 
    #define TFT_Ivory                   0xFFFE 
#endif        //  #FFFFF0
#ifndef TFT_Khaki 
    #define TFT_Khaki                   0xF731 
#endif        //  #F0E68C
#ifndef TFT_Lavender 
    #define TFT_Lavender                0xE73F 
#endif        //  #E6E6FA
#ifndef TFT_LavenderBlush 
    #define TFT_LavenderBlush           0xFF9E 
#endif        //  #FFF0F5
#ifndef TFT_LawnGreen 
    #define TFT_LawnGreen               0x7FE0 
#endif        //  #7CFC00
#ifndef TFT_LemonChiffon 
    #define TFT_LemonChiffon            0xFFD9 
#endif        //  #FFFACD
#ifndef TFFT_LightBlue 
    #define TFFT_LightBlue               0xAEDC 
#endif        //  #ADD8E6
#ifndef TFT_LightCoral 
    #define TFT_LightCoral              0xF410 
#endif        //  #F08080
#ifndef TFT_LightCyan 
    #define TFT_LightCyan               0xE7FF 
#endif        //  #E0FFFF
#ifndef TFT_LightGoldenRodYellow 
    #define TFT_LightGoldenRodYellow    0xFFDA 
#endif        //  #FAFAD2
#ifndef TFT_lightGray 
    #define TFT_lightGray               0xD69A 
#endif        //  #D3D3D3
#ifndef TFT_LightGreen 
    #define TFT_LightGreen              0x9772 
#endif        //  #90EE90
#ifndef TFT_LightPink 
    #define TFT_LightPink               0xFDB8 
#endif        //  #FFB6C1
#ifndef TFT_LightSalmon 
    #define TFT_LightSalmon             0xFD0F 
#endif        //  #FFA07A
#ifndef TFT_LightSeaGreen 
    #define TFT_LightSeaGreen           0x2595 
#endif        //  #20B2AA
#ifndef TFT_LightSkyBlue 
    #define TFT_LightSkyBlue            0x867F 
#endif        //  #87CEFA
#ifndef TFT_LightSlateGray 
    #define TFT_LightSlateGray          0x7453 
#endif        //  #778899
#ifndef TFT_LightSteelBlue 
    #define TFT_LightSteelBlue          0xB63B 
#endif        //  #B0C4DE
#ifndef TFT_LightYellow 
    #define TFT_LightYellow             0xFFFC 
#endif        //  #FFFFE0
#ifndef TFT_Lime 
    #define TFT_Lime                    0x07E0 
#endif        //  #00FF00
#ifndef TFT_LimeGreen 
    #define TFT_LimeGreen               0x3666 
#endif        //  #32CD32
#ifndef TFT_Linen 
    #define TFT_Linen                   0xFF9C 
#endif        //  #FAF0E6
#ifndef TFT_Magenta 
    #define TFT_Magenta                 0xF81F
#endif        //  #FF00FF
#ifndef TFT_Maroon 
    #define TFT_Maroon                  0x8000 
#endif        //  #800000
#ifndef TFT_MediumAquaMarine 
    #define TFT_MediumAquaMarine        0x6675 
#endif        //  #66CDAA
#ifndef TFT_MediumBlue 
    #define TFT_MediumBlue              0x0019 
#endif        //  #0000CD
#ifndef TFT_MediumOrchid 
    #define TFT_MediumOrchid            0xBABA 
#endif        //  #BA55D3
#ifndef TFT_MediumPurple 
    #define TFT_MediumPurple            0x939B 
#endif        //  #9370DB
#ifndef TFT_MediumSeaGreen 
    #define RGB565_MediumSeaGreen          0x3D8E 
#endif        //  #3CB371
#ifndef TFT_MediumSlateBlue 
    #define TFT_MediumSlateBlue         0x7B5D 
#endif        //  #7B68EE
#ifndef TFT_MediumSpringGreen 
    #define TFT_MediumSpringGreen       0x07D3 
#endif        //  #00FA9A
#ifndef TFT_MediumTurquoise 
    #define TFT_MediumTurquoise         0x4E99 
#endif        //  #48D1CC
#ifndef TFT_MediumVioletRed 
    #define TFT_MediumVioletRed         0xC0B0 
#endif        //  #C71585
#ifndef TFT_MidnightBlue 
    #define TFT_MidnightBlue            0x18CE 
#endif        //  #191970
#ifndef TFT_MintGreen 
    #define TFT_MintGreen               0xF7FF
#endif        //  #F5FFFA
#ifndef TFT_MistyRose 
    #define TFT_MistyRose               0xFF3C 
#endif        //  #FFE4E1
#ifndef TFT_Moccasin 
    #define TFT_Moccasin                0xFF36 
#endif        //  #FFE4B5
#ifndef TFT_NavajoWhite 
    #define TFT_NavajoWhite             0xFEF5 
#endif        //  #FFDEAD
#ifndef TFT_Navy 
    #define TFT_Navy                    0x0010 
#endif        //  #000080
#ifndef TFT_OldLace 
    #define TFT_OldLace                 0xFFBC 
#endif        //  #FDF5E6
#ifndef TFT_Olive 
    #define TFT_Olive                   0x8400 
#endif        //  #808000
#ifndef TFT_OliveDrab 
    #define TFT_OliveDrab               0x6C64 
#endif        //  #6B8E23	
#ifndef TFT_Orange 
    #define TFT_Orange                  0xFD20 
#endif        //  #FFA500
#ifndef TFT_OrangeRed 
    #define TFT_OrangeRed               0xFA20 
#endif        //  #FF4500
#ifndef TFT_Orchid 
    #define TFT_Orchid                  0xDB9A 
#endif        //  #DA70D6
#ifndef TFT_PaleGoldenRod 
    #define TFT_PaleGoldenRod           0xEF55 
#endif //  #EEE8AA
#ifndef TFT_PaleGreen 
    #define TFT_PaleGreen               0x9FD3 
#endif //  #98FB98
#ifndef TFT_PaleTurquoise 
    #define TFT_PaleTurquoise           0x9FD3 
#endif //  #98FB98
#ifndef TFT_PaleVioletRed 
    #define TFT_PaleVioletRed           0xDB92 
#endif //  #DB7093
#ifndef TFT_PapayaWhip 
    #define TFT_PapayaWhip              0xFF7A 
#endif //  #FFEFD5
#ifndef TFT_PeachPuff 
    #define TFT_PeachPuff 0xFED7 
#endif        //  #FFDAB9
#ifndef TFT_Peru 
    #define TFT_Peru                    0xCC27 
#endif        //  #CD853F
#ifndef TFT_Pink 
    #define TFT_Pink                    0xFE19 
#endif        //  #FFC0CB
#ifndef TFT_Plum 
    #define TFT_Plum                    0xDD1B 
#endif        //  #DDA0DD
#ifndef TFT_PowderBlue 
    #define TFT_PowderBlue              0xB71C 
#endif        //  #B0E0E6
#ifndef TFT_Purple 
    #define TFT_Purple                  0x8010 
#endif        //  #800080
#ifndef TFT_RebeccaPurple 
    #define TFT_RebeccaPurple           0x6193 
#endif        //  #663399	
#ifndef TFT_Red 
    #define TFT_Red                     0xF800 
#endif        //  #FF0000
#ifndef TFT_RoseyBrown 
    #define TFT_RoseyBrown               0xBC71 
#endif        //  #BC8F8F
#ifndef TFT_RoyalBlue 
    #define TFT_RoyalBlue               0x435C 
#endif        //  #4169E1
#ifndef TFT_SaddleBrown 
    #define TFT_SaddleBrown             0x8A22 
#endif        //  #8B4513
#ifndef TFT_Salmon 
    #define TFT_Salmon                  0xFC0E 
#endif        //  #FA8072
#ifndef TFT_SandyBrown 
    #define TFT_SandyBrown              0xF52C 
#endif        //  #F4A460
#ifndef TFT_SeaGreen 
    #define TFT_SeaGreen                0x2C4A 
#endif        //  #2E8B57
#ifndef TFT_SeaShell 
    #define TFT_SeaShell                0xFFBD               //  #FFF5EE
#endif
#ifndef TFT_Sienna 
    #define TFT_Sienna                  0xA285 
#endif        //  #A0522D
#ifndef TFT_Silver 
    #define TFT_Silver                  0xC618 
#endif        //  #C0C0C0
#ifndef TFT_SkyBlue 
    #define TFT_SkyBlue                 0x867D 
#endif        //  #87CEEB
#ifndef TFT_SlateBlue 
    #define RGB565_SlateBlue               0x6AD9 
#endif        //  #6A5ACD
#ifndef TFT_SlateGray
    #define TFT_SlateGray               0x7412 
#endif        //  #708090
#ifndef TFT_Snow 
    #define TFT_Snow                    0xFFDF 
#endif //  #FFFAFA
#ifndef TFT_SpringGreen 
    #define TFT_SpringGreen             0x07EF
#endif        //  #00FF7F
#ifndef TFT_SteelBlue 
    #define TFT_SteelBlue               0x4416 
#endif        //  #4682B4
#ifndef TFT_Tan 
        #define TFT_Tan                     0xD5B1 
#endif        //  #D2B48C
#ifndef TFT_Teal 
        #define TFT_Teal                    0xD5B1 
#endif        //  #D2B48C
#ifndef TFT_Thistle 
    #define TFT_Thistle                 0xDDFB 
#endif        //  #D8BFD8
#ifndef TFT_Tomato 
    #define TFT_Tomato                  0xFB08 
#endif        //  #FF6347
#ifndef TFT_Turquoise 
    #define TFT_Turquoise               0x471A 
#endif        //  #40E0D0
#ifndef TFT_Violet 
    #define TFT_Violet                  0xEC1D 
#endif        //  #EE82EE
#ifndef TFT_Wheat 
    #define TFT_Wheat                   0xF6F6 
#endif        //  #F5DEB3
#ifndef TFT_White 
    #define TFT_White                   0xFFFF 
#endif        //  #FFFFFF
#ifndef TFT_WhiteSmoke 
    #define TFT_WhiteSmoke              0xF7BE 
#endif        //  #F5F5F5
#ifndef TFT_Yellow 
    #define TFT_Yellow                  0xFFE0 
#endif        //  #FFFF00
#ifndef TFT_YellowGreen             
    #define           TFT_YellowGreen    0x9E66 
#endif        //  #9ACD32