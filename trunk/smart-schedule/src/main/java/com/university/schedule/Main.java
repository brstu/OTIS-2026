package com.university.schedule;

import java.util.logging.Level;
import java.util.logging.Logger;
import com.formdev.flatlaf.FlatLightLaf;
import com.university.schedule.model.*;
import com.university.schedule.storage.JsonStorageService;
import com.university.schedule.ui.MainWindow;

import javax.swing.SwingUtilities;
import java.io.File;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

public class Main {
    private static final Logger LOGGER = Logger.getLogger(Main.class.getName());
    public static void main(String[] args) { //стандартная точка входа любой джава программы 
        FlatLightLaf.setup(); //светлая тема для создания окна 
        SwingUtilities.invokeLater(() -> {
            try {
                JsonStorageService storage = new JsonStorageService(); //считывает ранее сохраненные натсройки 
                File settingsFile = new File("data/global_settings.json");
                File contextFile = new File("data/schedule_demo.json");

                GlobalSettings settings = storage.loadGlobalSettings(settingsFile);
                ScheduleContext context = storage.loadScheduleContext(contextFile);

                if (context.getGroups().isEmpty() || context.getGroups().stream().noneMatch(g -> g.getName().equals("ПО-18/26"))) { //проверка на пустоту 
                    seedBrGTU2026Data(settings, context);
                    storage.saveGlobalSettings(settings, settingsFile);
                    storage.saveScheduleContext(context, contextFile);
                }

                MainWindow window = new MainWindow(settings, context, storage); //собирает окно на экран 
                window.setVisible(true);
            } } catch (Exception e) {
    LOGGER.log(Level.SEVERE, "Ошибка запуска приложения", e);
}

            }
        });
    }

    private static void seedBrGTU2026Data(GlobalSettings settings, ScheduleContext context) {
        settings.setMaxLessonsPerDay(7);
        settings.setSaturdayEnabled(true);
        settings.getBellSchedule().clear();
        settings.getBellSchedule().put(1, "09:00 - 10:25");
        settings.getBellSchedule().put(2, "10:35 - 12:00");
        settings.getBellSchedule().put(3, "12:10 - 13:35");
        settings.getBellSchedule().put(4, "14:05 - 15:30");
        settings.getBellSchedule().put(5, "15:40 - 17:05");
        settings.getBellSchedule().put(6, "17:15 - 18:40");
        settings.getBellSchedule().put(7, "18:50 - 20:15");

        if (settings.getRooms().isEmpty()) {
            settings.setRooms(List.of(
                    new Room("r101", "101", "Лекционный зал", 120, List.of(LessonType.LECTURE)),
                    new Room("r214", "214", "Компьютерный класс", 16, List.of(LessonType.LAB, LessonType.PRACTICE)),
                    new Room("r215", "215", "Компьютерный класс", 16, List.of(LessonType.LAB, LessonType.PRACTICE)),
                    new Room("r318", "318", "Стандартная", 35, List.of(LessonType.PRACTICE, LessonType.LECTURE)),
                    new Room("r404", "404", "Стандартная", 35, List.of(LessonType.PRACTICE)),
                    new Room("r_chem", "502", "Химическая лаборатория", 20, List.of(LessonType.LAB)),
                    new Room("r_gym", "Спортзал", "Спортивный зал", 150, List.of(LessonType.PRACTICE))
            ));
        }

        String feis = "Факультет электронно-информационных систем (ФЭИС)";
        String ef = "Экономический факультет (ЭФ)";
        String msf = "Машиностроительный факультет (МСФ)";
        String asf = "Архитектурно-строительный факультет (АСФ)";
        String fise = "Факультет инженерных систем и экологии (ФИСЭ)";

        List<StudentGroup> groups = new ArrayList<>();

        // 1 КУРС (2026)
        addBatch(groups, ef, 1, 26, "Б-62-26", "ИЭ-1-26", "Л-27-26", "ТД-4-26", "ЭЛБ-9-26", "ЭМ-10-26", "ЭУ-43-26");
        addBatch(groups, msf, 1, 26, "ТЭАиА-34-26", "ПИТ-3-26", "РС-2-26", "Т-97-26", "ТМиО-16-26", "ТО-25-26", "АТП-26-26");
        addBatch(groups, asf, 1, 28, "А-52-26", "АД-9-26", "Д-31-26", "Н-21-26", "СГИ-368-26", "СГИ-369-26", "ЦМ-33-26", "ЭСТ-51-26");
        addBatch(groups, feis, 1, 28, "АС-71/26", "ИИ-31/26", "ИИ-32/26", "КС-27/26", "МС-12/26", "ПО-18/26", "ПО-19/26", "Э-65/26");
        addBatch(groups, fise, 1, 26, "В-116-26", "ИС-2-26", "М-164-26", "М-165-26", "ТВ-24-26", "ЭК-1-26");

        // 2 КУРС (2025)
        addBatch(groups, ef, 2, 26, "ТД-3-25", "Л-25-25", "Л-26-25", "Б-61-25", "Б-60-25", "ЭУ-42-25", "ЭМ-8-25", "ЭМ-9-25", "ЭЛБ-8-25");
        addBatch(groups, fise, 2, 26, "В-115-25", "ИС-1-25", "М-162-25", "М-163-25", "ПД-16-25", "ТВ-23-25");
        addBatch(groups, feis, 2, 28, "АС-70/25", "ИИ-29/25", "ИИ-30/25", "КС-26/25", "МС-11/25", "ПО-16/25", "ПО-17/25", "Э-64/25");
        addBatch(groups, asf, 2, 28, "А-51-25", "АД-8-25", "Д-30-25", "Н-20-25", "СГИ-366-25", "СГИ-367-25", "ЦМ-32-25", "ЭСТ-50-25");
        addBatch(groups, msf, 2, 26, "АВС-18-25", "ПИТ-2-25", "РС-1-25", "Т-96-25", "ТМиО-15-25", "ТО-24-25", "АТП-25-25");

        // 3 КУРС (2024)
        addBatch(groups, msf, 3, 25, "АТП-24-24", "АВС-17-24", "ТМиО-14-24", "ТЭА-32-24", "ТО-23-24", "Т-95-24", "ТТ-1-24");
        addBatch(groups, fise, 3, 25, "В-114-24", "М-160-24", "М-161-24", "ПД-15-24", "ТВ-22-24");
        addBatch(groups, feis, 3, 26, "АС-67/24", "АС-68/24", "ИИ-27/24", "ИИ-28/24", "МС-10/24", "КС-24/24", "Э-63/24", "ПО-14/24", "ПО-15/24");
        addBatch(groups, asf, 3, 26, "АД-7-24", "А-50-24", "Д-29-24", "Н-19-24", "СГИ-365-24", "ЦМ-31-24", "ЭСТ-49-24");
        addBatch(groups, ef, 3, 25, "Б-59-24", "Л-23-24", "Л-24-24", "М-52-24", "Ф-42-24", "ЭЛБ-7-24", "ЭМ-7-24", "ЭУ-41-24", "ТД-2-24");

        // 4 КУРС
        addBatch(groups, feis, 4, 25, "ПЭ-24", "МС-9", "Э-62", "АС-65", "АС-66", "ИИ-25", "ИИ-26", "ПО-12", "ПО-13");
        addBatch(groups, asf, 4, 25, "Н-18", "СТ-48", "Д-28", "П-363", "П-364", "А-49", "АД-6");
        addBatch(groups, fise, 4, 25, "ПД-14", "В-113", "ТВ-21");
        addBatch(groups, ef, 4, 25, "Ф-41", "ЭУ-40", "Л-21", "Л-22", "ЭМ-6", "ЭЛБ-6", "М-51", "Б-58", "ТД-1");
        addBatch(groups, msf, 4, 25, "ТО-22", "Т-94", "ТМиО-13", "ТЭА-31", "АВС-16", "АТП-23", "АТП-24/1");

        // 5 КУРС (для специальностей с 5-летним обучением)
        addBatch(groups, asf, 5, 24, "Д-27", "А-48", "АД-5");
        addBatch(groups, fise, 5, 24, "ТВ-20");

        context.setGroups(groups);

        if (context.getTeachers().isEmpty()) {
            context.setTeachers(new ArrayList<>(List.of(
                    new Teacher("t1", "Дереченник С.С.", false, Map.of()),
                    new Teacher("t2", "Дворник Ю.И.", false, Map.of()),
                    new Teacher("t3", "Иванов А.В.", false, Map.of()),
                    new Teacher("t4", "Петрова Е.Н.", true, Map.of())
            )));
        }

        // Дисциплины оставляем пустыми по вашему требованию — добавляются вручную в справочнике
        context.setSubjects(new ArrayList<>());
        context.setLessons(new ArrayList<>());
    }

    private static void addBatch(List<StudentGroup> list, String faculty, int course, int students, String... names) {
        for (String name : names) {
            String id = "g_" + name.replaceAll("[^a-zA-Zа-яА-Я0-9]", "_");
            int half = students / 2;
            list.add(new StudentGroup(id, name, faculty, course, students, false, List.of(
                    new Subgroup(id + "_a", "Подгруппа А", half),
                    new Subgroup(id + "_b", "Подгруппа Б", students - half)
            )));
        }
    }
}
