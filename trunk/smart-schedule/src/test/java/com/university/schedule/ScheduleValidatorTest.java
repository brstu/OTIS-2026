package com.university.schedule;

import com.university.schedule.logic.ScheduleGenerator;
import com.university.schedule.logic.ScheduleValidator;
import com.university.schedule.model.*;
import com.university.schedule.storage.JsonStorageService;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import java.io.File;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.*;

public class ScheduleValidatorTest {
    private GlobalSettings settings;
    private ScheduleContext context;
    private ScheduleValidator validator;

    @BeforeEach
    void setUp() {
        settings = new GlobalSettings();
        settings.setSaturdayEnabled(false);
        settings.setRooms(List.of(
                new Room("r1", "101", 50, List.of(LessonType.LECTURE)),
                new Room("r2", "202", 15, List.of(LessonType.LAB, LessonType.PRACTICE)),
                new Room("r3", "203", 15, List.of(LessonType.LAB, LessonType.PRACTICE))
        ));

        context = new ScheduleContext();
        context.setTeachers(List.of(
                new Teacher("t1", "Иванов И.И.", false, Map.of(1, List.of(1, 2, 3, 4), 2, List.of(1, 2))),
                new Teacher("t2", "Петрова А.С.", true, Map.of()),
                new Teacher("t3", "Сидоров В.В.", true, Map.of())
        ));
        context.setGroups(List.of(
                new StudentGroup("g1", "ИТ-21", 25, false, List.of(
                        new Subgroup("sg1", "Подгруппа А", 12),
                        new Subgroup("sg2", "Подгруппа Б", 13)
                )),
                new StudentGroup("g2", "ИТ-22", 20, false, List.of())
        ));
        context.setSubjects(List.of(
                new Subject("s1", "Математика", LessonType.LECTURE, 16, 1, 16, "t1", "g1", null),
                new Subject("s1_2", "Алгебра", LessonType.LECTURE, 16, 1, 16, "t2", "g1", null),
                new Subject("s2", "Программирование (А)", LessonType.LAB, 16, 1, 16, "t2", "g1", "sg1"),
                new Subject("s3", "Физика (Б)", LessonType.LAB, 16, 1, 16, "t3", "g1", "sg2"),
                new Subject("s4", "История", LessonType.LECTURE, 8, 1, 8, "t2", "g2", null),
                new Subject("s5", "Философия", LessonType.LECTURE, 8, 9, 16, "t2", "g2", null)
        ));
        validator = new ScheduleValidator();
    }
    
    //корректная пара не вызывает ложных срабатываний валидатора 
    @Test
    void test01_ValidLessonNoConflicts() {
        context.setLessons(List.of(new Lesson("l1", "s1", "r1", 1, 1, WeekType.BOTH)));
        assertTrue(validator.validate(context, settings).isEmpty());
    }

    //ошибка при попытке поставить пару на 6 день, если суббота выключена
    @Test
    void test02_SaturdayDisabledConflict() {
        context.setLessons(List.of(new Lesson("l1", "s4", "r1", 6, 1, WeekType.BOTH)));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //та же пара в субботу проходит без ошибок если суббота включена
    @Test
    void test03_SaturdayEnabledNoConflict() {
        settings.setSaturdayEnabled(true);
        context.setLessons(List.of(new Lesson("l1", "s4", "r1", 6, 1, WeekType.BOTH)));
        assertTrue(validator.validate(context, settings).isEmpty());
    }

    //ошибка при постановке лабы в лекционный зал
    @Test
    void test04_WrongRoomTypeConflict() {
        context.setLessons(List.of(new Lesson("l1", "s2", "r1", 1, 1, WeekType.BOTH)));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //ошибка если вс. группу поместить в маленький кабинет
    @Test
    void test05_RoomCapacityExceededForWholeGroup() {
        Subject bigLab = new Subject("s_big", "Лаба всей группе", LessonType.LAB, 16, 1, 16, "t2", "g1", null);
        context.setSubjects(List.of(bigLab));
        context.setLessons(List.of(new Lesson("l1", "s_big", "r2", 1, 1, WeekType.BOTH)));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //подгруппа успешно усешно помещается в нормальный кабинет
    @Test
    void test06_SubgroupFitsInSmallRoom() {
        context.setLessons(List.of(new Lesson("l1", "s2", "r2", 1, 1, WeekType.BOTH)));
        assertTrue(validator.validate(context, settings).isEmpty());
    }

    //ошибка если преподу ставят 5 пару в пн если он работате только 1-4
    @Test
    void test07_TeacherUnavailableSlotConflict() {
        context.setLessons(List.of(new Lesson("l1", "s1", "r1", 1, 5, WeekType.BOTH)));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //ошибка при назначении двух разных пар в одну аудиторию одновременно
    @Test
    void test08_RoomDoubleBookingConflict() {
        context.setLessons(List.of(
                new Lesson("l1", "s1", "r1", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s4", "r1", 1, 1, WeekType.BOTH)
        ));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //ошибка если препод ведет одну каждуб неделю и по верхним
    @Test
    void test09_TeacherDoubleBookingBothAndUpper() {
        Subject t1Second = new Subject("s_t1", "Геометрия", LessonType.LECTURE, 16, 1, 16, "t1", "g2", null);
        context.setSubjects(List.of(context.getSubjects().get(0), t1Second));
        context.setLessons(List.of(
                new Lesson("l1", "s1", "r1", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s_t1", "r1", 1, 1, WeekType.UPPER)
        ));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //две пары в одном слоте не конфликтуют если одна по верхней неделе а другая а другая по нижней
    @Test
    void test10_UpperAndLowerWeeksSameSlotNoConflict() {
        context.setLessons(List.of(
                new Lesson("l1", "s1", "r1", 1, 1, WeekType.UPPER),
                new Lesson("l2", "s1_2", "r1", 1, 1, WeekType.LOWER)
        ));
        assertTrue(validator.validate(context, settings).isEmpty());
    }

    //подгруппы могут заниматься одновременно в разынх кабинетах
    @Test
    void test11_DifferentSubgroupsSameTimeNoConflict() {
        context.setLessons(List.of(
                new Lesson("l1", "s2", "r2", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s3", "r3", 1, 1, WeekType.BOTH)
        ));
        assertTrue(validator.validate(context, settings).isEmpty());
    }

    //ошибка, если одной и той же подгруппе поставили две пары одновременно
    @Test
    void test12_SameSubgroupDoubleBookingConflict() {
        Subject sg1Second = new Subject("s_sg1_2", "ООП (А)", LessonType.PRACTICE, 16, 1, 16, "t3", "g1", "sg1");
        context.setSubjects(List.of(context.getSubjects().get(2), sg1Second));
        context.setLessons(List.of(
                new Lesson("l1", "s2", "r2", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s_sg1_2", "r3", 1, 1, WeekType.BOTH)
        ));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //ошибка, если в одно время стоит лекция для всей группы и лаба для ее подгруппы
    @Test
    void test13_WholeGroupAndSubgroupSameTimeConflict() {
        context.setLessons(List.of(
                new Lesson("l1", "s1", "r1", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s2", "r2", 1, 1, WeekType.BOTH)
        ));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //предмет в разных неделях не конфликтуют в одном слоте
    @Test
    void test14_NonOverlappingSemesterWeeksNoConflict() {
        context.setLessons(List.of(
                new Lesson("l1", "s4", "r1", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s5", "r1", 1, 1, WeekType.BOTH)
        ));
        assertTrue(validator.validate(context, settings).isEmpty());
    }

    //ошибка если превышел лимит пар
    @Test
    void test15_ExceedingTotalLessonsConflict() {
        context.setLessons(List.of(
                new Lesson("l1", "s1", "r1", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s1", "r1", 1, 2, WeekType.BOTH)
        ));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //обнаружены форточки некрасивые у группы
    @Test
    void test16_GroupWindowDetectedWithoutHoursOverflow() {
        context.setLessons(List.of(
                new Lesson("l1", "s1", "r1", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s1_2", "r1", 1, 3, WeekType.BOTH)
        ));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //обнаружение форточки у преподов
    @Test
    void test17_TeacherWindowDetected() {
        Subject t1Second = new Subject("s_t1_2", "Дискретная математика", LessonType.LECTURE, 16, 1, 16, "t1", "g2", null);
        context.setSubjects(List.of(context.getSubjects().get(0), t1Second));
        context.setLessons(List.of(
                new Lesson("l1", "s1", "r1", 1, 1, WeekType.BOTH),
                new Lesson("l2", "s_t1_2", "r1", 1, 3, WeekType.BOTH)
        ));
        assertFalse(validator.validate(context, settings).isEmpty());
    }

    //комплексная проверка автосоставления и сохранения загрузки через джсун
    @Test
    void test18_AutoGeneratorAndJsonStorage() throws Exception {
        context.setSubjects(List.of(new Subject("s1", "Математика", LessonType.LECTURE, 16, 1, 16, "t1", "g1", null)));
        ScheduleGenerator gen = new ScheduleGenerator();
        assertTrue(gen.autoGenerate(context, settings));
        assertEquals(1, context.getLessons().size());

        JsonStorageService storage = new JsonStorageService();
        File tmp = new File("target/test_ctx.json");
        storage.saveScheduleContext(context, tmp);
        ScheduleContext loaded = storage.loadScheduleContext(tmp);
        assertEquals(3, loaded.getTeachers().size());
        assertEquals(1, loaded.getLessons().size());
    }
}
