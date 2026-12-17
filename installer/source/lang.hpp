// the texts of the installer, in the languages that Leylak has and with the same numbers.
#pragma once

#include <array>

namespace lang {

enum Id {
    Installing, GoingBack, PuttingBack, Getting, Keeping,
    Failed, NoLeylak, NoBackup, NothingKept, NoWrite,
    Ready, UsedCopy, ReadyInfo, Restored, RestoredInfo,
    Active, ActiveInfo, Start, StartInfo,
    DefaultMenu, OnCard, Kept, DoNotTurnOff,
    Update, MakeDefault, GoBack, Exit, Back, UpToDate,
    Count
};

struct Language {
    const char* name;
    const char* code; // of the console
    std::array<const char*, Count> text;
};

inline constexpr Language LANGUAGES[]{
    {"English", "en", {
        "Installing…", "Going back…", "Your old menu is being put back.", "Getting the newest Leylak.", "Keeping your old menu and putting Leylak in its place.",
        "That did not work", "Leylak could not be downloaded. Check your internet.", "Your old menu could not be kept, so nothing changed.", "There is no menu to go back to.", "The SD card could not be written. Your menu is still there.",
        "Leylak is ready", "It could not be downloaded, so the copy on the SD card was used.", "It is your homebrew menu now. Exit to open it.", "Your old menu is back", "Leylak is still on your SD card, as an app.",
        "Leylak is your menu", "You can update it, or go back to your old menu.", "Make Leylak your menu", "Your menu is kept, and one button brings it back.",
        "Default menu", "Leylak on the SD card", "Menu that is kept", "Do not turn off the console.",
        "Update Leylak", "Make Leylak the default", "Go back to", "Exit", "Back", "Leylak is up to date."}},
    {"日本語", "ja", {
        "インストール中…", "元に戻しています…", "以前のメニューを戻しています。", "最新の Leylak を取得しています。", "以前のメニューを保存し、Leylak に置き換えています。",
        "うまくいきませんでした", "Leylak をダウンロードできません。接続を確認してください。", "以前のメニューを保存できないため、何も変更していません。", "戻せるメニューがありません。", "SD カードに書き込めません。メニューはそのままです。",
        "Leylak の準備完了", "ダウンロードできないため、SD カードのコピーを使いました。", "Homebrew メニューになりました。終了すると開きます。", "以前のメニューに戻りました", "Leylak はアプリとして SD カードに残っています。",
        "Leylak を使用中です", "更新するか、以前のメニューに戻せます。", "Leylak をメニューにする", "今のメニューは保存され、ボタン一つで戻せます。",
        "標準のメニュー", "SD カードの Leylak", "保存したメニュー", "本体の電源を切らないでください。",
        "Leylak を更新", "Leylak を標準にする", "元に戻す:", "終了", "戻る", "Leylak は最新です。"}},
    {"Français", "fr", {
        "Installation…", "Retour en arrière…", "Votre ancien menu est remis en place.", "Récupération du dernier Leylak.", "Votre ancien menu est conservé et Leylak prend sa place.",
        "Cela n’a pas marché", "Impossible de télécharger Leylak. Vérifiez votre connexion.", "Votre ancien menu n’a pas pu être conservé, rien n’a changé.", "Il n’y a pas de menu à restaurer.", "Écriture impossible sur la carte SD. Votre menu est intact.",
        "Leylak est prêt", "Téléchargement impossible, la copie de la carte SD a été utilisée.", "C’est maintenant votre menu homebrew. Quittez pour l’ouvrir.", "Votre ancien menu est de retour", "Leylak reste sur votre carte SD, comme application.",
        "Leylak est votre menu", "Vous pouvez le mettre à jour ou revenir à l’ancien menu.", "Faites de Leylak votre menu", "Votre menu est conservé, un bouton suffit pour le retrouver.",
        "Menu par défaut", "Leylak sur la carte SD", "Menu conservé", "N’éteignez pas la console.",
        "Mettre à jour Leylak", "Définir Leylak par défaut", "Revenir à", "Quitter", "Retour", "Leylak est à jour."}},
    {"Deutsch", "de", {
        "Wird installiert…", "Wird zurückgesetzt…", "Dein altes Menü wird zurückgebracht.", "Das neueste Leylak wird geladen.", "Dein altes Menü wird gesichert und durch Leylak ersetzt.",
        "Das hat nicht geklappt", "Leylak konnte nicht geladen werden. Prüfe dein Internet.", "Dein altes Menü ließ sich nicht sichern, nichts wurde geändert.", "Es gibt kein Menü zum Zurückholen.", "Die SD-Karte ist nicht beschreibbar. Dein Menü ist noch da.",
        "Leylak ist bereit", "Download nicht möglich, die Kopie auf der SD-Karte wurde benutzt.", "Es ist jetzt dein Homebrew-Menü. Beende, um es zu öffnen.", "Dein altes Menü ist zurück", "Leylak bleibt als App auf deiner SD-Karte.",
        "Leylak ist dein Menü", "Du kannst es aktualisieren oder zum alten Menü zurück.", "Mach Leylak zu deinem Menü", "Dein Menü wird gesichert, eine Taste bringt es zurück.",
        "Standardmenü", "Leylak auf der SD-Karte", "Gesichertes Menü", "Schalte die Konsole nicht aus.",
        "Leylak aktualisieren", "Leylak als Standard", "Zurück zu", "Beenden", "Zurück", "Leylak ist aktuell."}},
    {"Italiano", "it", {
        "Installazione…", "Ripristino…", "Il vecchio menu torna al suo posto.", "Scarico l’ultima versione di Leylak.", "Conservo il vecchio menu e metto Leylak al suo posto.",
        "Non ha funzionato", "Impossibile scaricare Leylak. Controlla la connessione.", "Impossibile conservare il vecchio menu, nulla è cambiato.", "Non c’è un menu da ripristinare.", "Impossibile scrivere sulla scheda SD. Il tuo menu è ancora lì.",
        "Leylak è pronto", "Download non riuscito, è stata usata la copia sulla scheda SD.", "Ora è il tuo menu homebrew. Esci per aprirlo.", "Il vecchio menu è tornato", "Leylak resta sulla scheda SD come app.",
        "Leylak è il tuo menu", "Puoi aggiornarlo o tornare al vecchio menu.", "Scegli Leylak come menu", "Il tuo menu viene conservato, un tasto lo riporta.",
        "Menu predefinito", "Leylak sulla scheda SD", "Menu conservato", "Non spegnere la console.",
        "Aggiorna Leylak", "Rendi Leylak predefinito", "Torna a", "Esci", "Indietro", "Leylak è aggiornato."}},
    {"Español", "es", {
        "Instalando…", "Volviendo atrás…", "Tu menú anterior vuelve a su sitio.", "Obteniendo el Leylak más reciente.", "Guardando tu menú anterior y poniendo Leylak en su lugar.",
        "No ha funcionado", "No se pudo descargar Leylak. Revisa tu conexión.", "No se pudo guardar tu menú anterior, nada ha cambiado.", "No hay ningún menú al que volver.", "No se pudo escribir en la tarjeta SD. Tu menú sigue ahí.",
        "Leylak está listo", "No se pudo descargar, se usó la copia de la tarjeta SD.", "Ya es tu menú homebrew. Sal para abrirlo.", "Tu menú anterior ha vuelto", "Leylak sigue en tu tarjeta SD como aplicación.",
        "Leylak es tu menú", "Puedes actualizarlo o volver a tu menú anterior.", "Haz de Leylak tu menú", "Tu menú se guarda y un botón lo recupera.",
        "Menú predeterminado", "Leylak en la tarjeta SD", "Menú guardado", "No apagues la consola.",
        "Actualizar Leylak", "Usar Leylak por defecto", "Volver a", "Salir", "Atrás", "Leylak está actualizado."}},
    {"简体中文", "zh-Hans", {
        "正在安装…", "正在还原…", "正在放回原来的菜单。", "正在获取最新的 Leylak。", "正在保存原来的菜单，并换成 Leylak。",
        "没有成功", "无法下载 Leylak，请检查网络。", "无法保存原来的菜单，因此没有任何更改。", "没有可以还原的菜单。", "无法写入 SD 卡，你的菜单仍然保留。",
        "Leylak 已就绪", "无法下载，已使用 SD 卡上的副本。", "它现在是你的自制软件菜单，退出即可打开。", "原来的菜单已恢复", "Leylak 仍作为应用保留在 SD 卡上。",
        "Leylak 是你的菜单", "你可以更新它，或恢复原来的菜单。", "将 Leylak 设为菜单", "原来的菜单会被保存，按一个键即可恢复。",
        "默认菜单", "SD 卡上的 Leylak", "已保存的菜单", "请勿关闭主机。",
        "更新 Leylak", "将 Leylak 设为默认", "恢复", "退出", "返回", "Leylak 已是最新版本。"}},
    {"한국어", "ko", {
        "설치하는 중…", "되돌리는 중…", "이전 메뉴를 되돌리고 있습니다.", "최신 Leylak을 받고 있습니다.", "이전 메뉴를 보관하고 Leylak으로 바꾸고 있습니다.",
        "실패했습니다", "Leylak을 받지 못했습니다. 인터넷을 확인하세요.", "이전 메뉴를 보관할 수 없어 아무것도 바꾸지 않았습니다.", "되돌릴 메뉴가 없습니다.", "SD 카드에 쓸 수 없습니다. 메뉴는 그대로 있습니다.",
        "Leylak 준비 완료", "받을 수 없어 SD 카드에 있는 파일을 사용했습니다.", "이제 홈브루 메뉴입니다. 종료하면 열립니다.", "이전 메뉴로 돌아왔습니다", "Leylak은 앱으로 SD 카드에 남아 있습니다.",
        "Leylak을 사용 중입니다", "업데이트하거나 이전 메뉴로 돌아갈 수 있습니다.", "Leylak을 메뉴로 쓰기", "지금 메뉴는 보관되며 버튼 하나로 되돌립니다.",
        "기본 메뉴", "SD 카드의 Leylak", "보관된 메뉴", "본체를 끄지 마세요.",
        "Leylak 업데이트", "Leylak을 기본으로 설정", "되돌리기:", "종료", "뒤로", "Leylak이 최신 버전입니다."}},
    {"Nederlands", "nl", {
        "Installeren…", "Terugzetten…", "Je oude menu wordt teruggezet.", "De nieuwste Leylak wordt opgehaald.", "Je oude menu wordt bewaard en Leylak komt ervoor in de plaats.",
        "Dat is niet gelukt", "Leylak kon niet worden gedownload. Controleer je internet.", "Je oude menu kon niet worden bewaard, er is niets veranderd.", "Er is geen menu om naar terug te gaan.", "Schrijven naar de SD-kaart lukt niet. Je menu staat er nog.",
        "Leylak is klaar", "Downloaden lukte niet, de kopie op de SD-kaart is gebruikt.", "Het is nu je homebrewmenu. Sluit af om het te openen.", "Je oude menu is terug", "Leylak staat nog als app op je SD-kaart.",
        "Leylak is je menu", "Je kunt het bijwerken of teruggaan naar je oude menu.", "Maak van Leylak je menu", "Je menu wordt bewaard, met één knop is het terug.",
        "Standaardmenu", "Leylak op de SD-kaart", "Bewaard menu", "Zet de console niet uit.",
        "Leylak bijwerken", "Leylak als standaard", "Terug naar", "Afsluiten", "Terug", "Leylak is up-to-date."}},
    {"Português", "pt", {
        "Instalando…", "Voltando…", "Seu menu antigo está sendo restaurado.", "Baixando o Leylak mais recente.", "Guardando seu menu antigo e colocando o Leylak no lugar.",
        "Não funcionou", "Não foi possível baixar o Leylak. Verifique sua internet.", "Não foi possível guardar seu menu antigo, nada mudou.", "Não há menu para restaurar.", "Não foi possível gravar no cartão SD. Seu menu continua lá.",
        "O Leylak está pronto", "Não foi possível baixar, a cópia do cartão SD foi usada.", "Agora ele é seu menu homebrew. Saia para abri-lo.", "Seu menu antigo voltou", "O Leylak continua no cartão SD como aplicativo.",
        "O Leylak é seu menu", "Você pode atualizá-lo ou voltar ao menu antigo.", "Faça do Leylak seu menu", "Seu menu fica guardado e um botão o traz de volta.",
        "Menu padrão", "Leylak no cartão SD", "Menu guardado", "Não desligue o console.",
        "Atualizar o Leylak", "Tornar o Leylak padrão", "Voltar para", "Sair", "Voltar", "O Leylak está atualizado."}},
    {"Русский", "ru", {
        "Установка…", "Возврат…", "Прежнее меню возвращается на место.", "Загружается новейший Leylak.", "Прежнее меню сохраняется, Leylak занимает его место.",
        "Не получилось", "Не удалось загрузить Leylak. Проверьте интернет.", "Не удалось сохранить прежнее меню, ничего не изменено.", "Нет меню, к которому можно вернуться.", "Не удалось записать на SD-карту. Ваше меню на месте.",
        "Leylak готов", "Загрузить не удалось, использована копия с SD-карты.", "Теперь это ваше меню homebrew. Выйдите, чтобы открыть его.", "Прежнее меню вернулось", "Leylak остался на SD-карте как приложение.",
        "Leylak — ваше меню", "Его можно обновить или вернуть прежнее меню.", "Сделайте Leylak своим меню", "Ваше меню сохранится, одна кнопка вернёт его.",
        "Меню по умолчанию", "Leylak на SD-карте", "Сохранённое меню", "Не выключайте консоль.",
        "Обновить Leylak", "Сделать Leylak основным", "Вернуть", "Выход", "Назад", "Установлена последняя версия Leylak."}},
    {"繁體中文", "zh-Hant", {
        "正在安裝…", "正在還原…", "正在放回原本的選單。", "正在取得最新的 Leylak。", "正在保存原本的選單，並換成 Leylak。",
        "沒有成功", "無法下載 Leylak，請檢查網路。", "無法保存原本的選單，因此沒有任何變更。", "沒有可以還原的選單。", "無法寫入 SD 卡，你的選單仍然保留。",
        "Leylak 已就緒", "無法下載，已使用 SD 卡上的副本。", "它現在是你的自製軟體選單，離開即可開啟。", "原本的選單已恢復", "Leylak 仍以應用程式保留在 SD 卡上。",
        "Leylak 是你的選單", "你可以更新它，或恢復原本的選單。", "將 Leylak 設為選單", "原本的選單會被保存，按一個鍵即可恢復。",
        "預設選單", "SD 卡上的 Leylak", "已保存的選單", "請勿關閉主機。",
        "更新 Leylak", "將 Leylak 設為預設", "恢復", "離開", "返回", "Leylak 已是最新版本。"}},
    {"Svenska", "sv", {
        "Installerar…", "Går tillbaka…", "Din gamla meny läggs tillbaka.", "Hämtar senaste Leylak.", "Din gamla meny sparas och Leylak tar dess plats.",
        "Det gick inte", "Leylak kunde inte laddas ner. Kontrollera ditt internet.", "Din gamla meny kunde inte sparas, inget har ändrats.", "Det finns ingen meny att gå tillbaka till.", "Det gick inte att skriva till SD-kortet. Din meny finns kvar.",
        "Leylak är redo", "Det gick inte att ladda ner, kopian på SD-kortet användes.", "Nu är den din homebrewmeny. Avsluta för att öppna den.", "Din gamla meny är tillbaka", "Leylak finns kvar på SD-kortet som en app.",
        "Leylak är din meny", "Du kan uppdatera den eller gå tillbaka till din gamla meny.", "Gör Leylak till din meny", "Din meny sparas och en knapp tar tillbaka den.",
        "Standardmeny", "Leylak på SD-kortet", "Sparad meny", "Stäng inte av konsolen.",
        "Uppdatera Leylak", "Gör Leylak till standard", "Tillbaka till", "Avsluta", "Tillbaka", "Leylak är uppdaterad."}},
    {"Tiếng Việt", "vi", {
        "Đang cài đặt…", "Đang khôi phục…", "Đang đưa menu cũ trở lại.", "Đang tải Leylak mới nhất.", "Đang giữ lại menu cũ và thay bằng Leylak.",
        "Không thành công", "Không tải được Leylak. Hãy kiểm tra mạng.", "Không giữ lại được menu cũ nên chưa thay đổi gì.", "Không có menu nào để khôi phục.", "Không ghi được vào thẻ SD. Menu của bạn vẫn còn đó.",
        "Leylak đã sẵn sàng", "Không tải được nên đã dùng bản có trên thẻ SD.", "Đây là menu homebrew của bạn. Thoát để mở.", "Menu cũ đã trở lại", "Leylak vẫn còn trên thẻ SD như một ứng dụng.",
        "Leylak là menu của bạn", "Bạn có thể cập nhật hoặc quay lại menu cũ.", "Dùng Leylak làm menu", "Menu của bạn được giữ lại, một nút là khôi phục được.",
        "Menu mặc định", "Leylak trên thẻ SD", "Menu được giữ lại", "Đừng tắt máy.",
        "Cập nhật Leylak", "Đặt Leylak làm mặc định", "Quay lại", "Thoát", "Quay lại", "Leylak đã là bản mới nhất."}},
    {"Українська", "uk", {
        "Встановлення…", "Повернення…", "Попереднє меню повертається на місце.", "Завантажується найновіший Leylak.", "Попереднє меню зберігається, Leylak займає його місце.",
        "Не вдалося", "Не вдалося завантажити Leylak. Перевірте інтернет.", "Не вдалося зберегти попереднє меню, нічого не змінено.", "Немає меню, до якого можна повернутися.", "Не вдалося записати на SD-карту. Ваше меню на місці.",
        "Leylak готовий", "Завантажити не вдалося, використано копію з SD-карти.", "Тепер це ваше меню homebrew. Вийдіть, щоб відкрити його.", "Попереднє меню повернулося", "Leylak залишився на SD-карті як застосунок.",
        "Leylak — ваше меню", "Його можна оновити або повернути попереднє меню.", "Зробіть Leylak своїм меню", "Ваше меню збережеться, одна кнопка поверне його.",
        "Типове меню", "Leylak на SD-карті", "Збережене меню", "Не вимикайте консоль.",
        "Оновити Leylak", "Зробити Leylak типовим", "Повернути", "Вийти", "Назад", "Встановлено останню версію Leylak."}},
    {"Türkçe", "tr", {
        "Yükleniyor…", "Geri alınıyor…", "Eski menün yerine konuyor.", "En yeni Leylak alınıyor.", "Eski menün saklanıyor, Leylak yerine konuyor.",
        "Olmadı", "Leylak indirilemedi. İnternetini kontrol et.", "Eski menün saklanamadı, hiçbir şey değişmedi.", "Saklanan bir menü yok.", "SD karta yazılamadı. Menün yerinde duruyor.",
        "Leylak hazır", "İndirilemedi, SD karttaki kopya kullanıldı.", "Homebrew menün artık Leylak. Açmak için çık.", "Eski menün geri geldi", "Leylak, uygulama olarak SD kartında duruyor.",
        "Menün artık Leylak", "Güncelleyebilir ya da eski menüne dönebilirsin.", "Leylak menün olsun", "Şimdiki menün saklanır, tek tuşla geri alırsın.",
        "Varsayılan menü", "SD karttaki Leylak", "Saklanan menü", "Konsolu kapatma.",
        "Leylak'ı güncelle", "Leylak'ı varsayılan yap", "Geri al:", "Çık", "Geri", "Leylak güncel."}},
    {"Magyar", "hu", {
        "Telepítés…", "Visszaállítás…", "A régi menüd visszakerül a helyére.", "A legújabb Leylak letöltése.", "A régi menüd mentése, a helyére a Leylak kerül.",
        "Nem sikerült", "A Leylak nem tölthető le. Ellenőrizd az internetet.", "A régi menüt nem sikerült menteni, semmi sem változott.", "Nincs menü, amelyhez vissza lehetne térni.", "Nem lehet írni az SD-kártyára. A menüd a helyén van.",
        "A Leylak készen áll", "Nem sikerült letölteni, az SD-kártyán lévő példány lett használva.", "Mostantól ez a homebrew menüd. Lépj ki a megnyitásához.", "Visszatért a régi menüd", "A Leylak alkalmazásként az SD-kártyán marad.",
        "A Leylak a menüd", "Frissítheted, vagy visszatérhetsz a régi menüdhöz.", "Legyen a Leylak a menüd", "A menüd megmarad, egy gomb visszahozza.",
        "Alapértelmezett menü", "Leylak az SD-kártyán", "Mentett menü", "Ne kapcsold ki a konzolt.",
        "Leylak frissítése", "Leylak alapértelmezetté tétele", "Vissza:", "Kilépés", "Vissza", "A Leylak naprakész."}},
};

} // namespace lang
