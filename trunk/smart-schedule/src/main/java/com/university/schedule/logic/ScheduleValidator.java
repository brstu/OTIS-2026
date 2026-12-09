package com.university.schedule.logic;

import com.university.schedule.model.*;
import java.util.*;

public class ScheduleValidator {

    public List<Conflict> validate(ScheduleContext ctx, GlobalSettings settings) {
        return validateInternal(ctx, settings, true);
    }

    public List<Conflict> validateWithoutWindows(ScheduleContext ctx, GlobalSettings settings) {
        return validateInternal(ctx, settings, false);
    }

    private List<Conflict> validateInternal(ScheduleContext ctx, GlobalSettings settings, boolean checkWindows) {
        List<Conflict> conflicts = new ArrayList<>();

        Map<String, Subject> subjectMap = new HashMap<>();
        for (Subject s : ctx.getSubjects()) subjectMap.put(s.getId(), s);

        Map<String, Room> roomMap = new HashMap<>();
        for (Room r : settings.getRooms()) roomMap.put(r.getId(), r);

        Map<String, Teacher> teacherMap = new HashMap<>();
        for (Teacher t : ctx.getTeachers()) teacherMap.put(t.getId(), t);

        Map<String, StudentGroup> groupMap = new HashMap<>();
        for (StudentGroup g : ctx.getGroups()) groupMap.put(g.getId(), g);

        List<Lesson> lessons = ctx.getLessons();

        // 1. Проверка одиночных пар (суббота, тип/категория аудитории, вместимость с учётом потока, доступность преподавателя)
        for (Lesson l : lessons) {
            if (!settings.isSaturdayEnabled() && l.getDayOfWeek() == 6) {
                conflicts.add(new Conflict(l.getId(), "Занятия в субботу отключены в настройках"));
            }

            Subject subj = subjectMap.get(l.getSubjectId());
            Room room = roomMap.get(l.getRoomId());
            if (subj == null || room == null) continue;

            if (!room.getAllowedTypes().contains(subj.getType())) {
                conflicts.add(new Conflict(l.getId(), "Ауд. " + room.getNumber() + " не подходит для типа " + subj.getType()));
            }

            String reqCat = subj.getRequiredRoomCategory();
            if (reqCat != null && !reqCat.equalsIgnoreCase("Любая") && !reqCat.equalsIgnoreCase(room.getCategory())) {
                conflicts.add(new Conflict(l.getId(), "Нужна аудитория категории «" + reqCat + "», а выбрана «" + room.getCategory() + "»"));
            }

            // Расчёт требуемых мест (если поток — суммируем студентов всех групп потока в этом же слоте)
            int neededSeats = getNeededSeatsForLesson(l, subj, lessons, subjectMap, groupMap);
            if (neededSeats > room.getCapacity()) {
                String streamNote = hasStream(subj) ? " (поток " + subj.getStreamId() + ")" : "";
                conflicts.add(new Conflict(l.getId(), "Мало мест в ауд. " + room.getNumber() + streamNote + " (" + neededSeats + " > " + room.getCapacity() + ")"));
            }

            Teacher teacher = teacherMap.get(subj.getTeacherId());
            if (teacher != null && teacher.getAvailableSlots() != null && !teacher.getAvailableSlots().isEmpty()) {
                List<Integer> allowed = teacher.getAvailableSlots().get(l.getDayOfWeek());
                if (allowed == null || !allowed.contains(l.getLessonNumber())) {
                    conflicts.add(new Conflict(l.getId(), "Преподаватель " + teacher.getFullName() + " не может вести в это время"));
                }
            }
        }

        // 2. Попарные конфликты в одном слоте (с учётом того, что группы одного потока могут сидеть в одной аудитории у одного преподавателя)
        for (int i = 0; i < lessons.size(); i++) {
            for (int j = i + 1; j < lessons.size(); j++) {
                Lesson l1 = lessons.get(i);
                Lesson l2 = lessons.get(j);

                if (l1.getDayOfWeek() != l2.getDayOfWeek() || l1.getLessonNumber() != l2.getLessonNumber()) continue;

                boolean weekOverlap = (l1.getWeekType() == WeekType.BOTH || l2.getWeekType() == WeekType.BOTH || l1.getWeekType() == l2.getWeekType());
                if (!weekOverlap) continue;

                Subject s1 = subjectMap.get(l1.getSubjectId());
                Subject s2 = subjectMap.get(l2.getSubjectId());
                if (s1 == null || s2 == null) continue;

                boolean semesterOverlap = Math.max(s1.getStartWeek(), s2.getStartWeek()) <= Math.min(s1.getEndWeek(), s2.getEndWeek());
                if (!semesterOverlap) continue;

                boolean sameStream = isSameStreamLesson(l1, s1, l2, s2);

                // Конфликт аудитории (разрешено, если это один и тот же поток)
                if (Objects.equals(l1.getRoomId(), l2.getRoomId()) && !sameStream) {
                    conflicts.add(new Conflict(l1.getId(), "Аудитория занята другой парой"));
                    conflicts.add(new Conflict(l2.getId(), "Аудитория занята другой парой"));
                }

                // Конфликт преподавателя (разрешено, если это один и тот же поток в той же аудитории)
                if (Objects.equals(s1.getTeacherId(), s2.getTeacherId()) && !sameStream) {
                    conflicts.add(new Conflict(l1.getId(), "Преподаватель уже ведет другую пару"));
                    conflicts.add(new Conflict(l2.getId(), "Преподаватель уже ведет другую пару"));
                }

                // Конфликт группы/подгруппы (одна и та же группа не может быть на двух парах одновременно, даже в потоке)
                if (Objects.equals(s1.getGroupId(), s2.getGroupId())) {
                    if (s1.getSubgroupId() == null || s2.getSubgroupId() == null || Objects.equals(s1.getSubgroupId(), s2.getSubgroupId())) {
                        conflicts.add(new Conflict(l1.getId(), "Накладка у группы/подгруппы"));
                        conflicts.add(new Conflict(l2.getId(), "Накладка у группы/подгруппы"));
                    }
                }
            }
        }

        // 3. Проверка превышения лимита часов по предмету
        Map<String, Integer> plannedHours = new HashMap<>();
        for (Lesson l : lessons) {
            Subject s = subjectMap.get(l.getSubjectId());
            if (s == null) continue;
            int weeks = Math.max(1, s.getEndWeek() - s.getStartWeek() + 1);
            int count = (l.getWeekType() == WeekType.BOTH) ? weeks : (weeks + 1) / 2;
            plannedHours.merge(s.getId(), count, Integer::sum);
        }

        for (Lesson l : lessons) {
            Subject s = subjectMap.get(l.getSubjectId());
            if (s != null && plannedHours.getOrDefault(s.getId(), 0) > s.getTotalLessons()) {
                conflicts.add(new Conflict(l.getId(), "Превышен лимит пар по предмету " + s.getName()));
            }
        }

        // 4. Проверка «форточек»
        if (checkWindows) {
            checkWindowsForEntities(ctx, settings, subjectMap, conflicts);
        }

        return conflicts;
    }

    private boolean hasStream(Subject s) {
        return s != null && s.getStreamId() != null && !s.getStreamId().isBlank();
    }

    private boolean isSameStreamLesson(Lesson l1, Subject s1, Lesson l2, Subject s2) {
        if (!hasStream(s1) || !hasStream(s2)) return false;
        return Objects.equals(s1.getStreamId(), s2.getStreamId())
                && Objects.equals(s1.getTeacherId(), s2.getTeacherId())
                && Objects.equals(l1.getRoomId(), l2.getRoomId())
                && l1.getWeekType() == l2.getWeekType();
    }

    private int getNeededSeatsForLesson(Lesson target, Subject targetSubj, List<Lesson> allLessons,
                                        Map<String, Subject> subjectMap, Map<String, StudentGroup> groupMap) {
        if (!hasStream(targetSubj)) {
            return getSingleSubjectSeats(targetSubj, groupMap);
        }
        int sum = 0;
        Set<String> countedGroups = new HashSet<>();
        for (Lesson other : allLessons) {
            if (other.getDayOfWeek() != target.getDayOfWeek() || other.getLessonNumber() != target.getLessonNumber()) continue;
            Subject otherSubj = subjectMap.get(other.getSubjectId());
            if (otherSubj != null && isSameStreamLesson(target, targetSubj, other, otherSubj)) {
                String key = otherSubj.getGroupId() + "_" + Objects.toString(otherSubj.getSubgroupId(), "ALL");
                if (countedGroups.add(key)) {
                    sum += getSingleSubjectSeats(otherSubj, groupMap);
                }
            }
        }
        return sum > 0 ? sum : getSingleSubjectSeats(targetSubj, groupMap);
    }

    private int getSingleSubjectSeats(Subject subj, Map<String, StudentGroup> groupMap) {
        StudentGroup group = groupMap.get(subj.getGroupId());
        if (group == null) return 0;
        int neededSeats = group.getTotalStudents();
        if (subj.getSubgroupId() != null) {
            for (Subgroup sg : group.getSubgroups()) {
                if (sg.getId().equals(subj.getSubgroupId())) {
                    neededSeats = sg.getStudentCount();
                    break;
                }
            }
        }
        return neededSeats;
    }

    private void checkWindowsForEntities(ScheduleContext ctx, GlobalSettings settings, Map<String, Subject> subjectMap, List<Conflict> conflicts) {
        int maxDays = settings.isSaturdayEnabled() ? 6 : 5;

        for (StudentGroup g : ctx.getGroups()) {
            if (g.isAllowWindows()) continue;
            for (int day = 1; day <= maxDays; day++) {
                for (WeekType wt : List.of(WeekType.UPPER, WeekType.LOWER)) {
                    List<Lesson> dayLessons = new ArrayList<>();
                    for (Lesson l : ctx.getLessons()) {
                        Subject s = subjectMap.get(l.getSubjectId());
                        if (s != null && Objects.equals(s.getGroupId(), g.getId()) && l.getDayOfWeek() == day
                                && (l.getWeekType() == WeekType.BOTH || l.getWeekType() == wt)) {
                            dayLessons.add(l);
                        }
                    }
                    detectGap(dayLessons, "Обнаружена форточка у группы " + g.getName(), conflicts);
                }
            }
        }

        for (Teacher t : ctx.getTeachers()) {
            if (t.isAllowWindows()) continue;
            for (int day = 1; day <= maxDays; day++) {
                for (WeekType wt : List.of(WeekType.UPPER, WeekType.LOWER)) {
                    List<Lesson> dayLessons = new ArrayList<>();
                    for (Lesson l : ctx.getLessons()) {
                        Subject s = subjectMap.get(l.getSubjectId());
                        if (s != null && Objects.equals(s.getTeacherId(), t.getId()) && l.getDayOfWeek() == day
                                && (l.getWeekType() == WeekType.BOTH || l.getWeekType() == wt)) {
                            dayLessons.add(l);
                        }
                    }
                    detectGap(dayLessons, "Обнаружена форточка у преподавателя " + t.getFullName(), conflicts);
                }
            }
        }
    }

    private void detectGap(List<Lesson> dayLessons, String msg, List<Conflict> conflicts) {
        if (dayLessons.size() < 2) return;
        TreeSet<Integer> nums = new TreeSet<>();
        for (Lesson l : dayLessons) nums.add(l.getLessonNumber());
        if (nums.last() - nums.first() + 1 > nums.size()) {
            for (Lesson l : dayLessons) conflicts.add(new Conflict(l.getId(), msg));
        }
    }
}