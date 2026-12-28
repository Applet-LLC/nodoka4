汎用キーバインディング変更ソフト「のどか」について

https://appletllc.com/ appletllc@gmail.com 2026-12-28


1. 概要
　「窓使いの憂鬱」というソフトの派生バージョンです。サポートや開発主体が異なりますので、ご注意ください。

　dot.nodokaという設定ファイルを用いて、ある程度自由に、キーボードの配列を変えることが可能です。

　サポートOSは、Windows 11 25H2以降です。Windows 10では評価しておらず、サポート外となります。
　デバイスドライバ x64(64bit)版は、Windows 11 25H2にてWHQL署名取得したものとなります。
　実行ファイル、DLLならびにデバイスドライバに署名が付いています。
　
　試用版は起動後30分で自動終了します。

　シェアウェアです。
　ソースコードは、EPL 2.0(Eclipse Public License 2.0) で https://github.com/Applet-LLC/nodoka4 にて公開しています。

　正式版(税込み$11(=1800円))は、https://appletllc.com/%e3%82%bd%e3%83%95%e3%83%88%e3%82%a6%e3%82%a7%e3%82%a2/ から購入可能です。
　決済にはGumroadを用いており、クレジットカードが必要となります。


2. インストール/起動/アンインストール/カスタマイズ方法

　制限事項、不具合等もあるので、詳細については下記をご覧ください。

　ご案内ページ	https://appletllc.com/web/nodoka.htm
  Q&A		https://appletllc.com/web/nodoka-QandA.htm
  ヘルプ	https://appletllc.com/web/nodoka-doc/README-ja.html

 (1)インストール方法
　　まず、動作中ののどかを終了させて、タスクマネージャーのスタートアップアプリで起動を有効にしている場合には、無効にしてください。

　　のどかのインストールを実施するには、まずVisual C++ v14 再頒布可能パッケージが必要です。
　　以下のページから、お使いのOSのアーキテクチャー64bit/32bitの別に応じて、x64, x86用のファイルをダウンロードして、実行してインストールを済ませてください。

　　サポートされている最新の Visual C++ 再頒布可能パッケージのダウンロード | Microsoft Learn
　　https://learn.microsoft.com/ja-jp/cpp/windows/latest-supported-vc-redist?view=msvc-170
　　https://aka.ms/vc14/vc_redist.x64.exe
　　https://aka.ms/vc14/vc_redist.x86.exe

　　ここで、Windowsを再起動してください。のどかが起動していない状態で、setupを実行することで、インストールが失敗することを防ぎます。
　　
　　setupファイルであるnodoka-4.35_sample_setup.exe (試用版), nodoka-4.35_setup.exe (正式版)のいずれかを管理者権限で実行してください。

　　デバイスドライバは、setup実行時にインストールされます。必要に応じてインストール確認のダイアログが表示されます。
　　またファイルのインストールが終わると、再起動を要求されるので、再起動してください。

　　再起動後、先にタスクマネージャーでのスタートアップ設定を無効にした場合には、有効にしてください。


 (2)実行方法
　スタートメニューに登録された 「のどか」をダブルクリックする。あるいはスタートアップに登録した場合には、Windowsログイン時に自動実行されます。
　なお試用版では、起動後30分で自動終了します。


 (3)アンインストール方法
　コントロールパネルのプログラムの追加と削除から「のどか」を見つけて、アンインストールしてください。
　アンインストールしても、実行中のファイルを削除できずに、c:\Program Files\nodokaフォルダにファイルが残ったり
　またショートカットが、スタートメニューやスタートアップに残ることがあります。
　その場合には、エクスプローラーから手作業で削除してください。

  デバイスドライバも同時に削除します。


 (4)使い方やカスタマイズ方法
　使い方やカスタマイズ方法については、上記ヘルプをご覧ください。

  また、英語ページでは、設定方法のサンプルがいくつかあります。
     https://www.appletllc.com/web/en/sample.htm


3. 制限事項やユーザサポートなど

　2.で記載したヘルプファイルをご覧ください。

　なお安定動作確保に努めますが、不具合が発生した場合、試用版、正式版に関わらず、その責任の所在は使用者にあります。あしからずご了承ください。

　ユーザサポート掲示板は、匿名であれば、https://jbbs.shitaraba.net/computer/41517/ です。
　こちらでもサポート可能ですが、直接、不具合報告されたい場合には、以下をご利用ください。
　リリース直後の不具合確認や報告は、こちらの方が早いです。
　https://github.com/Applet-LLC/nodoka4/issues


4. 著作権表示

繭 Version 4.00.0, のどか Version 4.01〜4.30
Copyright (C) 2008～2026 applet <applet@bp.iij4u.or.jp> All rights reserved.

ライセンスは、CPL(Common Public License)です。詳細は Common_Public_License_1_0.txt をご覧ください。Common_Public_License_1_0_JP.txt は、日本語参考訳です。
なお、これらのファイルは過去のバージョン（4.01〜4.30）に同梱していたものです。


のどか Version 4.31以降
Copyright (C) 2008～2026 applet <applet@bp.iij4u.or.jp> All rights reserved.

ライセンスは、EPL 2.0(Eclipse Public License 2.0)に変更されました。詳細は LICENSE.txt をご覧ください。LICENSE_JP.txt は、日本語参考訳です。


窓使いの憂鬱 Version 3.30以前

Copyright (C) 1999-2005, TAGA Nayuta <nayuta@users.sourceforge.net>
All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer. 
Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution. 
The name of the author may not be used to endorse or promote products derived from this software without specific prior written permission. 
THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.


Yet Another Mado tsukai no Yuutsu(YAMY)

  Copyright (C) 2009, KOBAYASHI Yoshiaki <gimy@users.sourceforge.jp>
    All rights reserved.

  Redistribution and use in source and binary forms,
  with or without modification, are permitted provided
  that the following conditions are met:

    1. Redistributions of source code must retain the above copyright
       notice, this list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above
       copyright notice, this list of conditions and the following
       disclaimer in the documentation and/or other materials provided
       with the distribution.
    3. The name of the author may not be used to endorse or promote
       products derived from this software without specific prior
       written permission. 

  THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS
  OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
  ARE DISCLAIMED. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT,
  INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
  (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
  HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
  STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
  IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
  THE POSSIBILITY OF SUCH DAMAGE.


Boost.Regex 
Copyright (c) 1998-2007 John Maddock

Boost.Program_options
Copyright (c) 2002-2004 Vladimir Prus

Boost C++ Libraries 1.85.0

This product includes software from the Boost C++ Libraries,
distributed under the Boost Software License, Version 1.0.
https://www.boost.org/

Boost Software License - Version 1.0 - August 17th, 2003

Permission is hereby granted, free of charge, to any person or
organization obtaining a copy of the software and accompanying
documentation covered by this license (the "Software") to use,
reproduce, display, distribute, execute, and transmit the Software,
and to prepare derivative works of the Software, and to permit
third-parties to whom the Software is furnished to do so, all subject
to the following:

The copyright notices in the Software and this entire statement,
including the above license grant, this restriction and the following
disclaimer, must be included in all copies of the Software, in whole
or in part, and all derivative works of the Software, unless such
copies or derivative works are solely in the form of machine-executable
object code generated by a source language processor.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, TITLE AND
NON-INFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR ANYONE
DISTRIBUTING THE SOFTWARE BE LIABLE FOR ANY DAMAGES OR OTHER LIABILITY,
WHETHER IN CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

天狼 sirius  http://www.sirius.spline.tv/wiki/WikiStart
The MIT License
Copyright (C) 2008-2010, MATSUMOTO Reiji <matsumoto@spline.oc.to>
Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.


5. 謝辞

偉大かつ、手放すことができない「窓使いの憂鬱」を作成された TAGA Nayuta氏。大変どうもありがとうございます。
また Vista向けの 3.30.1ソースを作成され、2chでのスレッドで公開してくださった無名の方、大変どうもありがとうございます。
また、YAMYを開発されたKOBAYASHI Yoshiaki氏。大変どうもありがとうございます。


6. 更新内容　（詳細や履歴についてはヘルプの改版履歴をご覧ください。）

2026-12-28 4.35

概要
・機能追加
　Windowsの入力言語によってキーの割り当てを変えられるモディファイヤ HKL0- から HKL7- と、ウィンドウごとにIMEの状態を覚える
　def option ImeMemory を追加しました。
・修正
　4.34で入った、モディファイヤキーを押し直すタイミングの不具合と、SEL- を使っていると「のどか」が突然終了することがある不具合を
　修正しました。
　また、Alt/Winを離すときに入力言語が切り替わることがある不具合と、&SetImeString でアプリが異常終了したり「のどか」が
　止まったりすることがある不具合という、以前からの不具合を修正しました。
　このほか、キーボードLLフック利用時にWinキーなどが押されたままになることがある不具合、ARM64環境でScancodeMapの変更に
　失敗する不具合を修正しました。

【機能追加】

(1) 入力言語を示すモディファイヤ HKL0- から HKL7- の追加
　Windowsの入力言語によって、キーの割り当てを変えられるようにしました。def option InputLocale で、HKL0- から HKL7- に入力言語を
　割り当てます。設定例は contrib の input-locale-sample.nodoka です。詳しくは、カスタマイズ方法のヘルプをご覧ください。

(2) ウィンドウごとのIMEの状態の記憶
　ウィンドウを切り替えて戻ったときに、IMEのON/OFFと入力モードを元に戻せるようにしました。def option ImeMemory = window で
　ウィンドウごとに覚え、carry で直前の状態を引き継ぎます。既定では動作しません。詳しくは、カスタマイズ方法のヘルプをご覧ください。

【修正】

(3) モディファイヤキーの押し直しを待つように修正
　4.34で、アクションが離したモディファイヤキーを、キーを離したときにすぐ押し直すようにしたため、Ctrlの2回押しで起動するアプリ
　(Cliborなど)が誤って起動することがありました。例えば、Ctrl+DにDeleteを割り当てていると、Ctrlを押したままDを押して離し、
　続けてCtrlを離したときに、Ctrlの2回押しと判定されていました。
　モディファイヤキーを離してから一定時間(既定600ms)が経つまで押し直しを待ち、その間に別のキーが押された場合は押し直さないように
　しました。待つ時間は def option ModifierRepressDelay で変更できます。0を指定すると押し直しません。
　詳しくは、カスタマイズ方法のヘルプをご覧ください。

(4) Alt/Winを離すときに入力言語が切り替わる不具合の修正
　アクションのためにAlt/Winを離すとき、メニューバーやスタートメニューが開かないよう、直前にダミーのキーを押して離しています。
　これまではダミーにShiftを使っていたため、Alt+Shiftの入力言語切り替えが有効な環境では、入力言語が切り替わることがありました。
　(例: A-F10 = _3 のとき、Alt+F10を押す)「窓使いの憂鬱」から引き継いだ動作で、4.34で押し直したAlt/Winを離すときにも
　ダミーを使うようになったため、起きやすくなっていました。
　ダミーを、仮想キーが割り当てられていないキー(スキャンコード0x74)に変更しました。文字は入力されず、IMEの状態や入力言語も
　変わりません。

(5) &SetImeString の不具合の修正
　文字列を受け取るアプリの側で、確保した範囲を超えてメモリーに書き込み、アプリが異常終了することがある不具合を修正しました。
　また、アプリが文字列を受け取らないときに「のどか」が止まり、キーを入力できなくなることがある不具合を修正しました。0.5秒待っても
　受け取られないときは、入力をあきらめます。

(6) SEL- を使っていると「のどか」が突然終了することがある不具合の修正
　4.34で、設定ファイルに SEL- を書いていると、クラス名がとても長いコントロールにフォーカスがあるときに、「のどか」が突然終了する
　ことがある不具合を修正しました。
　また、これと同じ種類のエラーが起きても「のどか」が終了しないようにしました。そのときは、記録を
　%TEMP%\nodoka_invalid_param_<プロセスID>.log に残します。このファイルが作られていたら、お知らせください。

(7) キーボードLLフック利用時に、モディファイヤキーが押されたままになる不具合の修正
　キーボードLLフック(-k)利用時に、Win+Rで「ファイル名を指定して実行」を開いた後などに、Winキーが押されたままになることがある
　不具合に対処しました。キーを押したことが「のどか」に伝わらず、離したことだけが伝わった場合に、Windows側でキーが押されたまま
　残っていました。Shift、Ctrl、Alt、Winが対象です。

(8) ARM64環境で、ScancodeMapの変更に失敗する不具合の修正
　ARM64環境で、起動時引数 -n によるScancodeMapの変更が、エラーコード1022で失敗する不具合を修正しました。

2026-12-16 4.34

概要
　サポートOSとして、Windows 11 25H2以降とし、ARM64にも対応しました。
　IME状態を取得するフックDLLの安定性を向上し、テキスト選択の有無を判定する SEL- 修飾子と、&SetImeStatusFallback を追加しました。
　あわせて、モディファイヤキー(Shift/Ctrl/Alt/Win)が押されたまま、または離されたままになる不具合と、Combo/TapDanceでキー入力の順序が
　入れ替わる不具合を修正しました。

(1) ARM64対応とサポートOS
　サポートOSとして、Windows 11 25H2以降のみとなります。Windows 10 でもインストールできますが、サポート対象外です。
　Windows 10 の最終版22H2では、4.30をお勧めします。
　ARM64版のドライバ(nodokad2)、セットアップ(setup_arm64)、DriverManager(DriverManager_arm64.exe)を追加しました。
　また、ARM64のプロセスからウィンドウ情報を取得するため、ARM64版のフックDLL(nodoka_arm64.dll)とヘルパー(nodoka_helper_arm64.exe)、
　IME状態取得用のフックDLL(sirius_hook_for_nodoka_arm64.dll)を追加しました。ARM64環境では、x64版の「のどか」がこれらを起動します。
　
(2) IME状態取得用フックDLLの安定性向上と、削除対応
　IME状態を取得するフックDLL(sirius_hook)について、各アプリへの読み込み時の処理を最小限にし、TSFによるIME状態の監視を書き直しました。
　IMEをOFFにした状態で起動したアプリで、後からONにしたときに変換モードを取得できない問題も修正しています。
　なお、sirius_hookが無い場合でも、のどかは動作可能としました。これはsirius_hookがロードされているとExplorerの起動が数秒遅くなるという
　不具合に対するワークアラウンドです。sirius_hookが無効の場合、IMEの状態ステータスは、ほとんど取れなくなります。

(3) テキスト選択状態を示すモディファイヤ SEL- の追加
　フォーカスのあるコントロールでテキストが選択されているかどうかを、キー割り当ての条件に使える SEL- 修飾子を追加しました。
　Edit/RichEditにはEM_GETSELで、それ以外にはUI Automationで判定します。
　詳しくは、カスタマイズ方法のヘルプをご覧ください。

(4) &SetImeStatusFallback の追加
　IMEの状態を設定する関数です。&SetImeStatus と同じ方法で設定し、うまくいかない場合は、SendInputによるVK_IME_ON/OFF(LLフックモードのみ)、
　$ToggleIME の順に試します。サンプルを contrib/ime.nodoka に追加しました。

(5) モディファイヤキーの押しっぱなし・離されたままの不具合の修正
　1) S-_1 のように、モディファイヤキーを含むアクションを割り当てたキーを離したときに、そのモディファイヤキーが押されたままになる
　　不具合を修正しました。
　2) リマップ後のアクションがモディファイヤキーを離した場合(_1 や ~S-Atmark など)に、ユーザーがまだ物理的に押しているそのキーを、
　　キーを離すときに押し直すようにしました。これまでは次のキー入力まで離されたままになり、直後のShift+クリックなどが効かないことがありました。
　　押し直したAlt/Winを離したときに、メニューバーやスタートメニューが開かないようにも対処しています。
　3) 別のキーのアクションがまだ必要としているモディファイヤキーを、キーを離したときに解放しないようにしました。
　　例えば、F5に S-_1、F6に S-_2 を割り当てて両方を押しているとき、F5を離すとF6が押されたままでもShiftが離されていました。
　4) def option SyncModifierGracePeriod を指定しているとき、アクションが意図的に離したモディファイヤキーを、
　　キーアップの取りこぼしと誤認して、ユーザーが押しているキーが離されたものとして扱ってしまう不具合を修正しました。

(6) Combo/TapDanceのキー入力順序・取りこぼしの修正
　1) Combo/TapDanceが成立せず、溜めていたキー入力を元に戻すときに、その間に離されたキーのキーアップに追い越されて、キーが
　　押されたままになる不具合を修正しました。(例: ComboDetector=strict-order で combo J K を設定して、K、Jの順に押したとき)
　2) ドライバモードで、ドライバへの読み取り要求が完了する前に次の要求を出してしまい、キー入力が失われてキーが押されたままに
　　なることがある不具合を修正しました。
　3) TapDanceの判定中に別のキーが押され、現在のタップ回数にアクションが無い場合に、そのキーが、元に戻したタップより先に出力される
　　不具合を修正しました。(例: tapdance A = tap1=S-A のとき、A A B と押すと B A A と出力されていた)

(7) その他の修正、仕様変更
　ドライバモードで、画面ロックの解除後に、ロック前のキー状態が残る不具合を修正しました。ロック画面で押したキーの離した操作が「のどか」に
　届かないため、Win+L の L が解除後に再処理され、キー割り当てが効かなくなったり、すぐに再ロックされたりしていました。

　スタートメニューのショートカット(「のどか」、GuiEdit)は、「Applet」フォルダ内に作成されます。以前のバージョンから更新した場合は、
　旧ショートカットが削除されます。

以上
