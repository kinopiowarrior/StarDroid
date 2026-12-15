package org.openbw.androidtest;

import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/** Independent short-caption corpus: source-language fallback must not become CJK. */
final class ReviewLocale192 {
  public static void main(String[] args) {
    String[] captions={"Получено повышение.","Недостаточно веспена.","Недостаточно минералов.",
      "Требуется больше припасов.","Постройте дополнительные пилоны.","Создайте больше владык.",
      "Не хватает энергии.","Не хватает места.","Разведайте территорию.","Доставка припасов.",
      "Спасите мирных жителей.","Вражеский командный пункт обнаружен.",
      "Завершите строительство до прибытия подкрепления.","Лейтенант Стуков ожидает ваших приказов.",
      "Наши воины вступили в бой.","Этот объект принадлежит другому игроку.",
      "Неизвестная боевая единица.","Бронетехника недоступна.","Увеличивает дальность стрельбы.",
      "Повышает скорость передвижения.","Восстанавливает очки здоровья.","Повреждения от огня.",
      "Космическая станция уничтожена.","Обнаружены ядерные ракеты.","Высший храмовник.",
      "Джим Рейнор должен выжить.","Отведите войска в безопасное место.","Выполнение задания.",
      "Точка сбора.","Приказ отменён."};
    int checks=0;
    for(String caption:captions) {
      byte[] raw=caption.getBytes(GameLanguage.RUSSIAN),before=raw.clone();
      Charset selected=GameLanguage.detectTextCharset116(Arrays.asList(raw),GameLanguage.RUSSIAN);
      if(!selected.equals(GameLanguage.RUSSIAN))throw new AssertionError("CJK override: "+caption+" => "+selected);
      if(!NativeScenarioText.decode(raw,0,raw.length,selected).equals(caption))throw new AssertionError("Caption altered: "+caption);
      if(!Arrays.equals(raw,before))throw new AssertionError("Raw scenario bytes mutated");
      byte[] utf8=caption.getBytes(StandardCharsets.UTF_8);
      if(!NativeScenarioText.decode(utf8,0,utf8.length,GameLanguage.WESTERN).equals(caption))throw new AssertionError("UTF8 precedence lost");
      checks+=4;
    }
    System.out.println("{\"passed\":true,\"captions\":"+captions.length+",\"checks\":"+checks+"}");
  }
}
