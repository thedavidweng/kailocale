#include "kailocale/localization.hpp"

#include <array>
#include <optional>

#include "kailocale/language_catalog.hpp"

namespace kailocale {

UiLanguage ui_language_from_code(LanguageCode code) {
    switch (code) {
    case pack_language_code("zh-Hans"):
    case pack_language_code("zh-CN"):
        return UiLanguage::ZhHans;
    case pack_language_code("zh-Hant"):
    case pack_language_code("zh-TW"):
        return UiLanguage::ZhHant;
    case pack_language_code("ja"):
        return UiLanguage::Ja;
    case pack_language_code("ko"):
        return UiLanguage::Ko;
    case pack_language_code("fr"):
    case pack_language_code("fr-CA"):
        return UiLanguage::Fr;
    case pack_language_code("de"):
        return UiLanguage::De;
    case pack_language_code("it"):
        return UiLanguage::It;
    case pack_language_code("es"):
    case pack_language_code("es-419"):
        return UiLanguage::Es;
    case pack_language_code("nl"):
        return UiLanguage::Nl;
    case pack_language_code("pt"):
    case pack_language_code("pt-BR"):
        return UiLanguage::Pt;
    case pack_language_code("ru"):
        return UiLanguage::Ru;
    case pack_language_code("pl"):
        return UiLanguage::Pl;
    case pack_language_code("th"):
        return UiLanguage::Th;
    case pack_language_code("en-US"):
    case pack_language_code("en-GB"):
    default:
        return UiLanguage::En;
    }
}

namespace {

struct RawLocalizedStrings {
    UiLanguage ui_language;
    const char* subtitle;
    const char* apply_note;
    const char* current_label;
    const char* supported_header;
    const char* unsupported_active_warning;
    const char* already_active_notice;
    const char* confirm_title;
    const char* confirm_current_label;
    const char* confirm_target_label;
    const char* confirm_notice;
    const char* confirm_button;
    const char* cancel_button;
    const char* applying_title;
    const char* applying_detail;
    const char* result_verified_title;
    const char* result_rejected_title;
    const char* result_rejected_detail;
    const char* result_mismatch_title;
    const char* result_mismatch_detail;
    const char* result_expected_label;
    const char* result_actual_label;
    const char* result_readback_failed_title;
    const char* result_readback_failed_detail;
    const char* result_reopen_apps_note;
    const char* result_reboot_note;
    const char* result_continue_button;
    const char* service_error_title;
    const char* service_error_detail;
    const char* stage_label;
    const char* result_label;
    const char* hint_select;
    const char* hint_exit;
};

static constexpr std::array<RawLocalizedStrings, 14> kRawTables{{
    {
        UiLanguage::En,
        "System Language",
        "Nothing changes until you confirm a language.",
        "Current",
        "Supported System Languages",
        "Your current language isn't in this list.",
        "This language is already in use.",
        "Apply System Language?",
        "Current",
        "Selected",
        "Updates system language now without restarting the console.",
        "Apply",
        "Cancel",
        "Applying System Language…",
        "Writing the setting and reading it back to verify.",
        "System Language Applied",
        "Language Change Rejected",
        "Settings service returned an error; active language unchanged.",
        "Language Not Applied",
        "The console reports a different language than the one you picked.",
        "Requested",
        "Actual",
        "Couldn't Confirm the Change",
        "The setting was saved, but the console didn't confirm the new language.",
        "Reopen running or other apps for them to use the new language.",
        "Keeping this language after a restart is not guaranteed.",
        "OK",
        "Settings Service Unavailable",
        "Unable to read system language configuration.",
        "Stage",
        "Result",
        "Select",
        "Exit",
    },
    {
        UiLanguage::ZhHans,
        "系统语言",
        "确认之前不会更改任何设置。",
        "当前语言",
        "系统支持的语言",
        "当前系统语言不在此列表中。",
        "当前已在使用此语言。",
        "确认应用系统语言？",
        "当前",
        "切换为",
        "将立即应用所选语言，无需重启主机。",
        "应用",
        "取消",
        "正在应用系统语言…",
        "正在写入设置并回读验证。",
        "系统语言已应用",
        "系统拒绝了语言更改",
        "系统设置服务返回错误，当前系统语言未更改。",
        "语言未应用",
        "主机报告的语言与所选语言不同。",
        "目标语言",
        "实际回读",
        "无法确认更改",
        "设置已保存，但主机未确认新语言。",
        "运行中或其他应用需重新打开才会显示新语言。",
        "重启主机后不保证保留此语言。",
        "确定",
        "无法访问系统设置服务",
        "无法读取系统语言配置。",
        "阶段",
        "结果码",
        "选择",
        "退出",
    },
    {
        UiLanguage::ZhHant,
        "系統語言",
        "確認之前不會變更任何設定。",
        "目前語言",
        "系統支援的語言",
        "目前系統語言不在此清單中。",
        "目前正在使用此語言。",
        "確認套用系統語言？",
        "目前",
        "切換為",
        "將立即套用所選語言，無需重新啟動主機。",
        "套用",
        "取消",
        "正在套用系統語言…",
        "正在寫入設定並回讀驗證。",
        "系統語言已套用",
        "系統拒絕了語言變更",
        "系統設定服務傳回錯誤，目前系統語言未變更。",
        "語言未套用",
        "主機回報的語言與所選語言不同。",
        "目標語言",
        "實際回讀",
        "無法確認變更",
        "設定已儲存，但主機未確認新語言。",
        "執行中或其他應用程式須重新開啟才會顯示新語言。",
        "重新啟動主機後不保證保留此語言。",
        "確定",
        "無法存取系統設定服務",
        "無法讀取系統語言設定。",
        "階段",
        "結果碼",
        "選擇",
        "離開",
    },
    {
        UiLanguage::Ja,
        "システム言語",
        "言語を決定するまで設定は変更されません。",
        "現在の言語",
        "対応しているシステム言語",
        "現在の言語はこのリストにありません。",
        "この言語はすでに設定されています。",
        "システム言語を変更しますか？",
        "現在",
        "変更先",
        "本体を再起動せずにシステム言語をすぐ変更します。",
        "決定",
        "キャンセル",
        "システム言語を変更しています…",
        "設定を書き込み、読み戻して確認しています。",
        "システム言語を変更しました",
        "言語の変更が拒否されました",
        "設定サービスがエラーを返したため、言語は変更されていません。",
        "言語が適用されませんでした",
        "本体が報告した言語は、選択した言語と異なります。",
        "指定",
        "実際",
        "変更を確認できませんでした",
        "設定は保存されましたが、本体で新しい言語を確認できませんでした。",
        "起動中や他のアプリは、再起動すると新しい言語が反映されます。",
        "本体を再起動した後もこの言語が保持されるとは限りません。",
        "OK",
        "設定サービスを利用できません",
        "システム言語の設定を読み取れませんでした。",
        "段階",
        "結果",
        "選択",
        "終了",
    },
    {
        UiLanguage::Ko,
        "시스템 언어",
        "언어를 확정하기 전까지 설정은 변경되지 않습니다.",
        "현재 언어",
        "지원되는 시스템 언어",
        "현재 언어가 이 목록에 없습니다.",
        "이미 사용 중인 언어입니다.",
        "시스템 언어를 변경할까요?",
        "현재",
        "선택",
        "본체를 다시 시작하지 않고 시스템 언어를 바로 변경합니다.",
        "적용",
        "취소",
        "시스템 언어를 적용하는 중…",
        "설정을 기록하고 다시 읽어 확인하고 있습니다.",
        "시스템 언어가 적용되었습니다",
        "언어 변경이 거부되었습니다",
        "설정 서비스가 오류를 반환하여 언어가 변경되지 않았습니다.",
        "언어가 적용되지 않음",
        "본체가 알려 준 언어가 선택한 언어와 다릅니다.",
        "요청",
        "실제",
        "변경을 확인할 수 없음",
        "설정은 저장되었지만 본체에서 새 언어를 확인하지 못했습니다.",
        "실행 중이거나 다른 앱은 다시 열어야 새 언어가 반영됩니다.",
        "본체를 다시 시작한 후에도 이 언어가 유지된다고 보장할 수 없습니다.",
        "확인",
        "설정 서비스를 사용할 수 없습니다",
        "시스템 언어 구성을 읽을 수 없습니다.",
        "단계",
        "결과",
        "선택",
        "종료",
    },
    {
        UiLanguage::Fr,
        "Langue de la console",
        "Rien ne change tant que vous ne confirmez pas.",
        "Actuelle",
        "Langues système prises en charge",
        "Votre langue actuelle ne figure pas dans cette liste.",
        "Cette langue est déjà utilisée.",
        "Appliquer la langue système ?",
        "Actuelle",
        "Choisie",
        "Met à jour la langue sans redémarrer la console.",
        "Appliquer",
        "Annuler",
        "Application de la langue…",
        "Écriture du paramètre et relecture pour vérification.",
        "Langue système appliquée",
        "Changement de langue refusé",
        "Le service a renvoyé une erreur ; la langue reste inchangée.",
        "Langue non appliquée",
        "La console indique une langue différente de celle choisie.",
        "Demandée",
        "Réelle",
        "Impossible de confirmer le changement",
        "Le réglage a été enregistré, mais la console n'a pas confirmé la nouvelle langue.",
        "Rouvrez les applications en cours pour appliquer la langue.",
        "Cette langue n'est pas garantie après un redémarrage.",
        "OK",
        "Service de paramètres indisponible",
        "Impossible de lire la configuration de langue.",
        "Étape",
        "Résultat",
        "Choisir",
        "Quitter",
    },
    {
        UiLanguage::De,
        "Systemsprache",
        "Nichts wird geändert, bis Sie eine Sprache bestätigen.",
        "Aktuell",
        "Unterstützte Systemsprachen",
        "Ihre aktuelle Sprache ist nicht in dieser Liste.",
        "Diese Sprache wird bereits verwendet.",
        "Systemsprache anwenden?",
        "Aktuell",
        "Auswahl",
        "Ändert die Systemsprache sofort ohne Neustart.",
        "Anwenden",
        "Abbrechen",
        "Systemsprache wird angewendet…",
        "Einstellung wird geschrieben und zur Prüfung zurückgelesen.",
        "Systemsprache angewendet",
        "Sprachänderung abgelehnt",
        "Einstellungsdienst meldete einen Fehler; Sprache unverändert.",
        "Sprache nicht übernommen",
        "Die Konsole meldet eine andere Sprache als die gewählte.",
        "Gewählt",
        "Tatsächlich",
        "Änderung nicht bestätigt",
        "Die Einstellung wurde gespeichert, aber die Konsole hat die neue Sprache nicht bestätigt.",
        "Laufende und andere Apps für die neue Sprache neu öffnen.",
        "Nach einem Neustart bleibt diese Sprache nicht garantiert erhalten.",
        "OK",
        "Einstellungsdienst nicht verfügbar",
        "Systemsprache konnte nicht gelesen werden.",
        "Schritt",
        "Ergebnis",
        "Wählen",
        "Beenden",
    },
    {
        UiLanguage::It,
        "Lingua di sistema",
        "Nulla cambia finché non confermi una lingua.",
        "Attuale",
        "Lingue di sistema supportate",
        "La lingua attuale non è in questo elenco.",
        "Questa lingua è già in uso.",
        "Applicare la lingua di sistema?",
        "Attuale",
        "Selezionata",
        "Aggiorna subito la lingua senza riavviare la console.",
        "Applica",
        "Annulla",
        "Applicazione lingua di sistema…",
        "Scrittura dell'impostazione e rilettura di verifica.",
        "Lingua di sistema applicata",
        "Cambio lingua rifiutato",
        "Il servizio ha restituito un errore; lingua invariata.",
        "Lingua non applicata",
        "La console indica una lingua diversa da quella scelta.",
        "Richiesta",
        "Effettiva",
        "Impossibile confermare la modifica",
        "L'impostazione è stata salvata, ma la console non ha confermato la nuova lingua.",
        "Riapri le app avviate per usare la nuova lingua.",
        "Non è garantito che questa lingua resti dopo un riavvio.",
        "OK",
        "Servizio impostazioni non disponibile",
        "Impossibile leggere la configurazione della lingua.",
        "Fase",
        "Risultato",
        "Seleziona",
        "Esci",
    },
    {
        UiLanguage::Es,
        "Idioma del sistema",
        "Nada cambia hasta que confirmes un idioma.",
        "Actual",
        "Idiomas del sistema compatibles",
        "Tu idioma actual no está en esta lista.",
        "Este idioma ya está en uso.",
        "¿Aplicar idioma del sistema?",
        "Actual",
        "Elegido",
        "Actualiza el idioma al instante sin reiniciar la consola.",
        "Aplicar",
        "Cancelar",
        "Aplicando idioma del sistema…",
        "Escribiendo el ajuste y releyendo para verificar.",
        "Idioma del sistema aplicado",
        "Cambio de idioma rechazado",
        "El servicio devolvió un error; el idioma no cambió.",
        "Idioma no aplicado",
        "La consola indica un idioma distinto del que elegiste.",
        "Solicitado",
        "Actual",
        "No se pudo confirmar el cambio",
        "El ajuste se guardó, pero la consola no confirmó el nuevo idioma.",
        "Vuelve a abrir las apps activas para ver el nuevo idioma.",
        "No se garantiza que este idioma se mantenga tras reiniciar.",
        "Aceptar",
        "Servicio de ajustes no disponible",
        "No se pudo leer la configuración de idioma.",
        "Etapa",
        "Resultado",
        "Elegir",
        "Salir",
    },
    {
        UiLanguage::Nl,
        "Systeemtaal",
        "Er verandert niets totdat je een taal bevestigt.",
        "Huidig",
        "Ondersteunde systeemtalen",
        "Je huidige taal staat niet in deze lijst.",
        "Deze taal is al in gebruik.",
        "Systeemtaal toepassen?",
        "Huidig",
        "Gekozen",
        "Past de systeemtaal direct aan zonder herstart.",
        "Toepassen",
        "Annuleren",
        "Systeemtaal toepassen…",
        "Instelling schrijven en teruglezen ter controle.",
        "Systeemtaal toegepast",
        "Taalwijziging geweigerd",
        "Instellingsservice gaf een fout; taal ongewijzigd.",
        "Taal niet toegepast",
        "De console meldt een andere taal dan je hebt gekozen.",
        "Gevraagd",
        "Werkelijk",
        "Wijziging niet bevestigd",
        "De instelling is opgeslagen, maar de console heeft de nieuwe taal niet bevestigd.",
        "Heropen actieve apps om de nieuwe taal te gebruiken.",
        "Na een herstart blijft deze taal niet gegarandeerd behouden.",
        "OK",
        "Instellingsservice niet beschikbaar",
        "Kan systeemtaalconfiguratie niet lezen.",
        "Stap",
        "Resultaat",
        "Kiezen",
        "Sluiten",
    },
    {
        UiLanguage::Pt,
        "Idioma do sistema",
        "Nada muda até você confirmar um idioma.",
        "Atual",
        "Idiomas do sistema compatíveis",
        "Seu idioma atual não está nesta lista.",
        "Este idioma já está em uso.",
        "Aplicar idioma do sistema?",
        "Atual",
        "Selecionado",
        "Atualiza o idioma agora sem reiniciar o console.",
        "Aplicar",
        "Cancelar",
        "Aplicando idioma do sistema…",
        "Gravando a configuração e relendo para verificar.",
        "Idioma do sistema aplicado",
        "Alteração de idioma recusada",
        "O serviço retornou um erro; o idioma não foi alterado.",
        "Idioma não aplicado",
        "O console informa um idioma diferente do escolhido.",
        "Solicitado",
        "Atual",
        "Não foi possível confirmar a alteração",
        "A configuração foi salva, mas o console não confirmou o novo idioma.",
        "Reabra os apps em execução para usar o novo idioma.",
        "Não é garantido que este idioma permaneça após reiniciar.",
        "OK",
        "Serviço de configurações indisponível",
        "Não foi possível ler a configuração de idioma.",
        "Etapa",
        "Resultado",
        "Selecionar",
        "Sair",
    },
    {
        UiLanguage::Ru,
        "Язык системы",
        "Ничего не изменится, пока вы не подтвердите язык.",
        "Текущий",
        "Поддерживаемые языки системы",
        "Текущего языка нет в этом списке.",
        "Этот язык уже используется.",
        "Применить язык системы?",
        "Текущий",
        "Выбранный",
        "Сразу обновляет язык системы без перезагрузки консоли.",
        "Применить",
        "Отмена",
        "Применение языка системы…",
        "Запись настройки и обратное чтение для проверки.",
        "Язык системы применён",
        "Изменение языка отклонено",
        "Служба настроек вернула ошибку; язык не изменён.",
        "Язык не применён",
        "Консоль сообщает другой язык, не тот, что вы выбрали.",
        "Запрошен",
        "Фактически",
        "Не удалось подтвердить изменение",
        "Настройка сохранена, но консоль не подтвердила новый язык.",
        "Перезапустите открытые приложения для смены языка.",
        "После перезагрузки этот язык может не сохраниться.",
        "ОК",
        "Служба настроек недоступна",
        "Не удалось прочитать параметры языка системы.",
        "Этап",
        "Код",
        "Выбрать",
        "Выход",
    },
    {
        UiLanguage::Pl,
        "Język systemu",
        "Nic się nie zmieni, dopóki nie potwierdzisz języka.",
        "Bieżący",
        "Obsługiwane języki systemu",
        "Bieżącego języka nie ma na tej liście.",
        "Ten język jest już używany.",
        "Zastosować język systemu?",
        "Bieżący",
        "Wybrany",
        "Natychmiast zmienia język systemu bez restartu konsoli.",
        "Zastosuj",
        "Anuluj",
        "Stosowanie języka systemu…",
        "Zapisywanie ustawienia i odczyt weryfikujący.",
        "Język systemu zastosowany",
        "Odrzucono zmianę języka",
        "Usługa ustawień zwróciła błąd; język bez zmian.",
        "Język nie został zastosowany",
        "Konsola zgłasza inny język niż wybrany.",
        "Wybrany",
        "Aktualny",
        "Nie można potwierdzić zmiany",
        "Ustawienie zapisano, ale konsola nie potwierdziła nowego języka.",
        "Otwórz ponownie uruchomione aplikacje, aby użyć nowego języka.",
        "Po ponownym uruchomieniu ten język może nie zostać zachowany.",
        "OK",
        "Usługa ustawień niedostępna",
        "Nie można odczytać konfiguracji języka systemu.",
        "Etap",
        "Wynik",
        "Wybierz",
        "Wyjdź",
    },
    {
        UiLanguage::Th,
        "ภาษาของระบบ",
        "ระบบจะยังไม่เปลี่ยนแปลงจนกว่าคุณจะยืนยันภาษา",
        "ภาษาปัจจุบัน",
        "ภาษาของระบบที่รองรับ",
        "ภาษาปัจจุบันไม่อยู่ในรายการนี้",
        "กำลังใช้ภาษานี้อยู่แล้ว",
        "ใช้ภาษาของระบบนี้หรือไม่?",
        "ปัจจุบัน",
        "ที่เลือก",
        "อัปเดตภาษาของระบบทันทีโดยไม่ต้องรีสตาร์ตเครื่อง",
        "ใช้งาน",
        "ยกเลิก",
        "กำลังเปลี่ยนภาษาของระบบ…",
        "กำลังบันทึกการตั้งค่าและอ่านกลับเพื่อตรวจสอบ",
        "เปลี่ยนภาษาของระบบแล้ว",
        "ระบบปฏิเสธการเปลี่ยนภาษา",
        "บริการตั้งค่าส่งคืนข้อผิดพลาด ภาษาเดิมยังคงอยู่",
        "ไม่ได้ใช้ภาษาที่เลือก",
        "เครื่องรายงานภาษาที่ต่างจากภาษาที่คุณเลือก",
        "ที่เลือก",
        "ที่อ่านได้",
        "ยืนยันการเปลี่ยนแปลงไม่ได้",
        "บันทึกการตั้งค่าแล้ว แต่เครื่องไม่ยืนยันภาษาใหม่",
        "กรุณาเปิดแอปที่ทำงานอยู่ใหม่อีกครั้งเพื่อแสดงภาษาใหม่",
        "ไม่รับประกันว่าภาษานี้จะยังคงอยู่หลังรีสตาร์ท",
        "ตกลง",
        "ไม่สามารถใช้งานบริการตั้งค่าได้",
        "ไม่สามารถอ่านการตั้งค่าภาษาของระบบได้",
        "ขั้นตอน",
        "ผลลัพธ์",
        "เลือก",
        "ออก",
    },
}};

LocalizedStrings materialize_strings(const RawLocalizedStrings& raw) {
    return LocalizedStrings{
        raw.ui_language,
        raw.subtitle,
        raw.apply_note,
        raw.current_label,
        raw.supported_header,
        raw.unsupported_active_warning,
        raw.already_active_notice,
        raw.confirm_title,
        raw.confirm_current_label,
        raw.confirm_target_label,
        raw.confirm_notice,
        raw.confirm_button,
        raw.cancel_button,
        raw.applying_title,
        raw.applying_detail,
        raw.result_verified_title,
        raw.result_rejected_title,
        raw.result_rejected_detail,
        raw.result_mismatch_title,
        raw.result_mismatch_detail,
        raw.result_expected_label,
        raw.result_actual_label,
        raw.result_readback_failed_title,
        raw.result_readback_failed_detail,
        raw.result_reopen_apps_note,
        raw.result_reboot_note,
        raw.result_continue_button,
        raw.service_error_title,
        raw.service_error_detail,
        raw.stage_label,
        raw.result_label,
        raw.hint_select,
        raw.hint_exit
    };
}

} // namespace

const LocalizedStrings& localized_strings(UiLanguage lang) {
    static std::array<std::optional<LocalizedStrings>, 14> materialized;
    std::size_t index = static_cast<std::size_t>(lang);
    if (index >= materialized.size()) {
        index = 0;
    }
    auto& slot = materialized[index];
    if (!slot.has_value()) {
        slot.emplace(materialize_strings(kRawTables[index]));
    }
    return *slot;
}

} // namespace kailocale
