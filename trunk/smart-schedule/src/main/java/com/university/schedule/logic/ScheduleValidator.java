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
        Map<String, Subject> subjectMap = mapById(ctx.getSubjects(), Subject::getId);
        Map<String, Room> roomMap = mapById(settings.getRooms(), Room::getId);
        Map<String, Teacher> teacherMap = mapById(ctx.getTeachers(), Teacher::getId);
        Map<String, StudentGroup> groupMap = mapById(ctx.getGroups(), StudentGroup::getId);

        List<Lesson> lessons = ctx.getLessons();
        validateSingleLessons(lessons, settings, subjectMap, roomMap, teacherMap, groupMap, conflicts);
        validatePairwiseConflicts(lessons, subjectMap, conflicts);
        validateHoursLimit(lessons, subjectMap, conflicts);

        if (checkWindows) {
            checkWindowsForEntities(ctx, settings, subjectMap, conflicts);
        }
        return conflicts;
    }

    private <T> Map<String, T> mapById(List<T> items, java.util.function.Function<T, String> idExtractor) {
        Map<String, T> map = new HashMap<>();
        for (T item : items) {
            map.put(idExtractor.apply(item), item);
        }
        return map;
    }

    private void validateSingleLessons(List<Lesson> lessons, GlobalSettings settings,
                                       Map<String, Subject> subjectMap, Map<String, Room> roomMap,
                                       Map<String, Teacher> teacherMap, Map<String, StudentGroup> groupMap,
                                       List<Conflict> conflicts) {
        for (Lesson l : lessons) {
            if (!settings.isSaturdayEnabled() && l.getDayOfWeek() == 6) {
                conflicts.add(new Conflict(l.getId(), "Занятия в субботу отключены в настройках"));
            }
            Subject subj = subjectMap.get(l.getSubjectId());
            Room room = roomMap.get(l.getRoomId());
            if (subj == null || room == null) continue;

            validateRoomConstraints(l, subj, room, lessons, subjectMap, groupMap, conflicts);
            validateTeacherAvailability(l, subj, teacherMap, conflicts);
        }
    }

    private void validateRoomConstraints(Lesson l, Subject subj, Room room, List<Lesson> lessons,
                                         Map<String, Subject> subjectMap, Map<String, StudentGroup> groupMap,
                                         List<Conflict> conflicts) {
        if (!room.getAllowedTypes().contains(subj.getType())) {
            conflicts.add(new Conflict(l.getId(), "Ауд. " + room.getNumber() + " не подходит для типа " + subj.getType()));
        }
        String reqCat = subj.getRequiredRoomCategory();
        if (reqCat != null && !reqCat.equalsIgnoreCase("Любая") && !reqCat.equalsIgnoreCase(room.getCategory())) {
            conflicts.add(new Conflict(l.getId(), "Нужна аудитория категории «" + reqCat + "», а выбрана «" + room.getCategory() + "»"));
        }
        int neededSeats = getNeededSeatsForLesson(l, subj, lessons, subjectMap, groupMap);
        if (neededSeats > room.getCapacity()) {
            String streamNote = hasStream(subj) ? " (поток " + subj.getStreamId() + ")" : "";
            conflicts.add(new Conflict(l.getId(), "Мало мест в ауд. " + room.getNumber() + streamNote + " (" + neededSeats + " > " + room.getCapacity() + ")"));
        }
    }

    private void validateTeacherAvailability(Lesson l, Subject subj, Map<String, Teacher> teacherMap, List<Conflict> conflicts) {
        Teacher teacher = teacherMap.get(subj.getTeacherId());
        if (teacher == null || teacher.getAvailableSlots() == null || teacher.getAvailableSlots().isEmpty()) {
            return;
        }
        List<Integer> allowed = teacher.getAvailableSlots().get(l.getDayOfWeek());
        if (allowed == null || !allowed.contains(l.getLessonNumber())) {
            conflicts.add(new Conflict(l.getId(), "Преподаватель " + teacher.getFullName() + " не может вести в это время"));
        }
    }

    private void validatePairwiseConflicts(List<Lesson> lessons, Map<String, Subject> subjectMap, List<Conflict> conflicts) {
        for (int i = 0; i < lessons.size(); i++) {
            for (int j = i + 1; j < lessons.size(); j++) {
                checkPairConflict(lessons.get(i), lessons.get(j), subjectMap, conflicts);
            }
        }
    }

    private void checkPairConflict(Lesson l1, Lesson l2, Map<String, Subject> subjectMap, List<Conflict> conflicts) {
        if (!isSameTimeSlot(l1, l2)) return;

        Subject s1 = subjectMap.get(l1.getSubjectId());
        Subject s2 = subjectMap.get(l2.getSubjectId());
        if (s1 == null || s2 == null || !hasSemesterOverlap(s1, s2)) return;

        boolean sameStream = isSameStreamLesson(l1, s1, l2, s2);
        if (Objects.equals(l1.getRoomId(), l2.getRoomId()) && !sameStream) {
            addPairConflict(l1, l2, "Аудитория занята другой парой", conflicts);
        }
        if (Objects.equals(s1.getTeacherId(), s2.getTeacherId()) && !sameStream) {
            addPairConflict(l1, l2, "Преподаватель уже ведет другую пару", conflicts);
        }
        if (hasGroupConflict(s1, s2)) {
            addPairConflict(l1, l2, "Накладка у группы/подгруппы", conflicts);
        }
    }

    private boolean isSameTimeSlot(Lesson l1, Lesson l2) {
        if (l1.getDayOfWeek() != l2.getDayOfWeek() || l1.getLessonNumber() != l2.getLessonNumber()) {
            return false;
        }
        return l1.getWeekType() == WeekType.BOTH || l2.getWeekType() == WeekType.BOTH || l1.getWeekType() == l2.getWeekType();
    }

    private boolean hasSemesterOverlap(Subject s1, Subject s2) {
        return Math.max(s1.getStartWeek(), s2.getStartWeek()) <= Math.min(s1.getEndWeek(), s2.getEndWeek());
    }

    private boolean hasGroupConflict(Subject s1, Subject s2) {
        if (!Objects.equals(s1.getGroupId(), s2.getGroupId())) return false;
        return s1.getSubgroupId() == null || s2.getSubgroupId() == null || Objects.equals(s1.getSubgroupId(), s2.getSubgroupId());
    }

    private void addPairConflict(Lesson l1, Lesson l2, String message, List<Conflict> conflicts) {
        conflicts.add(new Conflict(l1.getId(), message));
        conflicts.add(new Conflict(l2.getId(), message));
    }

    private void validateHoursLimit(List<Lesson> lessons, Map<String, Subject> subjectMap, List<Conflict> conflicts) {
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
        if (subj.getSubgroupId() == null) return group.getTotalStudents();
        return group.getSubgroups().stream()
                .filter(sg -> sg.getId().equals(subj.getSubgroupId()))
                .mapToInt(Subgroup::getStudentCount)
                .findFirst()
                .orElse(group.getTotalStudents());
    }

    private void checkWindowsForEntities(ScheduleContext ctx, GlobalSettings settings, Map<String, Subject> subjectMap, List<Conflict> conflicts) {
        int maxDays = settings.isSaturdayEnabled() ? 6 : 5;
        for (StudentGroup g : ctx.getGroups()) {
            if (!g.isAllowWindows()) {
                checkEntityWindows(ctx.getLessons(), subjectMap, maxDays,
                        s -> Objects.equals(s.getGroupId(), g.getId()),
                        "Обнаружена форточка у группы " + g.getName(), conflicts);
            }
        }
        for (Teacher t : ctx.getTeachers()) {
            if (!t.isAllowWindows()) {
                checkEntityWindows(ctx.getLessons(), subjectMap, maxDays,
                        s -> Objects.equals(s.getTeacherId(), t.getId()),
                        "Обнаружена форточка у преподавателя " + t.getFullName(), conflicts);
            }
        }
    }

    private void checkEntityWindows(List<Lesson> lessons, Map<String, Subject> subjectMap, int maxDays,
                                    java.util.function.Predicate<Subject> entityMatcher,
                                    String msg, List<Conflict> conflicts) {
        for (int day = 1; day <= maxDays; day++) {
            for (WeekType wt : List.of(WeekType.UPPER, WeekType.LOWER)) {
                List<Lesson> dayLessons = filterDayLessons(lessons, subjectMap, day, wt, entityMatcher);
                detectGap(dayLessons, msg, conflicts);
            }
        }
    }

    private List<Lesson> filterDayLessons(List<Lesson> lessons, Map<String, Subject> subjectMap, int day, WeekType wt,
                                          java.util.function.Predicate<Subject> entityMatcher) {
        List<Lesson> dayLessons = new ArrayList<>();
        for (Lesson l : lessons) {
            Subject s = subjectMap.get(l.getSubjectId());
            if (s != null && entityMatcher.test(s) && l.getDayOfWeek() == day
                    && (l.getWeekType() == WeekType.BOTH || l.getWeekType() == wt)) {
                dayLessons.add(l);
            }
        }
        return dayLessons;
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
