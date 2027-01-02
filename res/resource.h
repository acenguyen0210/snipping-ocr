/* Resource ids shared by sniplite.rc and the C sources. */
#pragma once

#define IDI_APP 1

#define IDD_SETTINGS 100
#define IDC_TABS 101

#define IDD_PAGE_GENERAL 110
#define IDD_PAGE_CAPTURE 111
#define IDD_PAGE_HOTKEYS 112
#define IDD_PAGE_ABOUT 113
#define IDD_PAGE_TRANSLATE 117
#define IDD_PAGE_RECORD 118
#define IDD_PAGE_DICT 119

#define IDC_AUTOSTART 120
#define IDC_TRAY 121
#define IDC_INI_PATH 122
#define IDC_OPEN_DIR 123
#define IDC_OPEN_INI 124
#define IDC_DEFAULTS 125 /* every page has its own reset button with this id */
#define IDC_DXGI 126
#define IDC_GDI 127
#define IDC_BUILTIN 128
#define IDC_VERSION 129
#define IDC_HINT 130

#define IDC_HK_FIELD 140 /* + HK_* - 1 */
#define IDC_HK_CLEAR 150 /* + HK_* - 1 */
#define IDC_HK_STATE 160 /* + HK_* - 1 */
#define IDC_HELPBTN 131
#define IDC_LANG 132 /* the language list, and the labels that get their text from lang_text.h */
#define IDC_LANG_LABEL 133
#define IDC_INI_GROUP 134
#define IDC_PATH_LABEL 135
#define IDC_MODE_LABEL 136
#define IDC_HK_LABEL1 137
#define IDC_HK_LABEL2 138
#define IDC_HK_LABEL3 139

/* explicit per-row ids (resource scripts cannot do arithmetic reliably) */
#define IDC_HK_FIELD1 140
#define IDC_HK_FIELD2 141
#define IDC_HK_FIELD3 142
#define IDC_HK_FIELD4 143
#define IDC_HK_FIELD5 144
#define IDC_HK_FIELD6 145
#define IDC_HK_FIELD7 146
#define IDC_HK_FIELD8 147
#define IDC_HK_FIELD9 148
#define IDC_HK_FIELD10 149
#define IDC_HK_CLEAR1 150
#define IDC_HK_CLEAR2 151
#define IDC_HK_CLEAR3 152
#define IDC_HK_CLEAR4 153
#define IDC_HK_CLEAR5 154
#define IDC_HK_CLEAR6 155
#define IDC_HK_CLEAR7 156
#define IDC_HK_CLEAR8 157
#define IDC_HK_CLEAR9 158
#define IDC_HK_CLEAR10 159
#define IDC_HK_STATE1 160
#define IDC_HK_STATE2 161
#define IDC_HK_STATE3 162
#define IDC_HK_STATE4 163
#define IDC_HK_STATE5 164
#define IDC_HK_STATE6 165
#define IDC_HK_STATE7 166
#define IDC_HK_STATE8 167
#define IDC_HK_STATE9 168
#define IDC_HK_STATE10 169

#define IDD_SHORTCUTS 170
#define IDC_LIST 171

/* preferences: the update page */
#define IDD_PAGE_UPDATE 180
#define IDC_U_VERSION 181
#define IDC_U_CHECK 182
#define IDC_U_STATUS 183
#define IDC_U_INSTALL 184
#define IDC_U_AUTO 185

/* preferences: the text recognition page */
#define IDD_PAGE_OCR 186
#define IDC_O_STATE 187
#define IDC_O_INSTALL 188
#define IDC_O_REMOVE 189
#define IDC_O_BAR 190
#define IDC_O_STATUS 191

/* preferences, more */
#define IDB_DONATE_QR 2
#define IDC_DONATE_GROUP 270
#define IDC_DONATE_QR 271
#define IDC_DONATE_HINT 272
#define IDC_DONATE_OWNER 273
#define IDC_DONATE_ACC 274
#define IDC_DONATE_BANK 275
#define IDC_DONATE_COPY 276
#define IDC_PIN_TOP 192
#define IDC_PROJECT 193 /* the About page: opens the project's page */
#define IDC_HK_LABEL4 240
#define IDC_HK_LABEL5 241
#define IDC_HK_LABEL6 194
#define IDC_HK_LABEL7 242
#define IDC_HK_LABEL8 243
#define IDC_HK_LABEL9 246
#define IDC_HK_LABEL10 247
#define IDC_TAGLINE 244
#define IDC_LICENSE 245
#define IDC_EXIT_ASK 195
#define IDC_THEME 196
#define IDC_THEME_LABEL 197
#define IDC_SAVE_LABEL 198 /* where files go and how they are named */
#define IDC_SAVE_DIR 199
#define IDC_SAVE_PICK 220
#define IDC_NAME_LABEL 223
#define IDC_NAME 224
#define IDC_ALSO_SAVE 225
#define IDC_PIN_TEXT 226
#define IDC_DETECT_LABEL 227 /* what a capture offers under the mouse */
#define IDC_DETECT 228
#define IDC_HK_FULLSCREEN 229 /* the hotkeys step aside for a full-screen program and for the ones listed */
#define IDC_HK_APPS_LABEL 230
#define IDC_HK_APPS 231

/* the list of programs the hotkeys step aside for (settings.c), and its text */
#define IDD_APPS 115
#define IDD_APPS_TEXT 116
#define IDC_APPS_NEW 232
#define IDC_APPS_EDIT 233
#define IDC_APPS_BROWSE 234
#define IDC_APPS_DELETE 235
#define IDC_APPS_TEXT 236
#define IDC_APPS_TEXT_LABEL 237
#define IDC_APPS_TEXT_EDIT 238

/* preferences: the translation page (QTranslate-style) */
#define IDC_TR_SVC_LABEL 250
#define IDC_TR_SVC 251
#define IDC_TR_SRC_LABEL 252
#define IDC_TR_SRC 253
#define IDC_TR_DST_LABEL 254
#define IDC_TR_DST 255
#define IDC_TR_ALT_LABEL 256
#define IDC_TR_ALT 257
#define IDC_TR_DCTRL 258
#define IDC_TR_MOUSE 259
#define IDC_TR_INSTANT 260
#define IDC_TR_PIN_POPUP 261

/* preferences: the screen recording page */
#define IDC_REC_FPS_LABEL 280
#define IDC_REC_FPS 281
#define IDC_REC_DEPTH_LABEL 282
#define IDC_REC_DEPTH 283
#define IDC_REC_SYS 284
#define IDC_REC_MIC 285
#define IDC_REC_ZOOM 286
#define IDC_REC_BLUR 287
#define IDC_REC_RIPPLE 288
#define IDC_REC_KEYS 289
#define IDC_REC_BG_LABEL 290
#define IDC_REC_BG 291
#define IDC_REC_ASPECT_LABEL 292
#define IDC_REC_ASPECT 293
#define IDC_REC_PAD_LABEL 294
#define IDC_REC_PAD 295
#define IDC_REC_CORNER_LABEL 296
#define IDC_REC_CORNER 297
#define IDC_REC_SHADOW 298
#define IDC_REC_OPEN 299

/* preferences: the dictionary plugin store page */
#define IDC_D_LIST 300
#define IDC_D_INSTALL 301
#define IDC_D_REMOVE 302
#define IDC_D_REFRESH 303
#define IDC_D_IMPORT 304
#define IDC_D_FOLDER 305
#define IDC_D_BAR 306
#define IDC_D_STATUS 307
#define IDC_D_INFO 308
#define IDC_D_IN_TRANS 309

/* the question before a capture is left (main.c) */
#define IDD_LEAVE 114
#define IDC_L_TEXT 221
#define IDC_L_ASK 222

/* installer */
#define IDD_SETUP 200
#define IDC_S_TITLE 201
#define IDC_S_SUB 202
#define IDC_S_PATH 203
#define IDC_S_AUTOSTART 204
#define IDC_S_OCR 205
#define IDC_S_BROWSE 206
#define IDR_APP_EXE 210
#define IDR_APP_COM 211
