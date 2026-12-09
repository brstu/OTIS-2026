package com.university.schedule.logic;

import com.university.schedule.model.*;
import java.util.*;

public class ScheduleGenerator {

    private final ScheduleValidator validator = new ScheduleValidator();

    private static class PlacementUnit {
        final List<Subject> subjects; // 1 предмет для обычной пары или N предметов для одного потока
        final WeekType weekType;

        PlacementUnit(List<Subject> subjects, WeekType weekType) {
            this.subjects = subjects;
            this.weekType = weekType;
        }
    }

    public boolean autoGenerate(ScheduleContext ctx, GlobalSettings settings) {
        // 1. Оставляем только жёстко закреплённые (pinned) пары, остальные очищаем
        ctx.getLessons().removeIf(l -> !l.isPinned());

        // Считаем, сколько пар уже закрыто закреплёнными слотами для каждого Subject
        Map<String, Integer> alreadyPlacedSlots = new HashMap<>();
        for (Lesson pinned : ctx.getLessons()) {
            alreadyPlacedSlots.merge(pinned.getSubjectId(), 1, Integer::sum);
        }

        // 2. Группируем предметы по потокам (streamId) или оставляем одиночными
        Map<String, List<Subject>> streamGroups = new LinkedHashMap<>();
        List<Subject> singleSubjects = new ArrayList<>();

        for (Subject s : ctx.getSubjects()) {
            if (s.getStreamId() != null && !s.getStreamId().isBlank()) {
                streamGroups.computeIfAbsent(s.getStreamId().trim(), k -> new ArrayList<>()).add(s);
            } else {
                singleSubjects.add(s);
            }
        }

        List<PlacementUnit> unitsToPlace = new ArrayList<>();

        // Потоковые единицы (ставим первыми, т.к. для них сложнее найти большую аудиторию и общее окно)
        for (List<Subject> groupList : streamGroups.values()) {
            Subject sample = groupList.get(0);
            int totalSlotsNeeded = calcSlotsNeeded(sample);
            int minAlreadyPlaced = groupList.stream()
                    .mapToInt(s -> alreadyPlacedSlots.getOrDefault(s.getId(), 0))
                    .min().orElse(0);
            int remaining = Math.max(0, totalSlotsNeeded - minAlreadyPlaced);
            WeekType wt = sample.getPreferredWeekType() != null ? sample.getPreferredWeekType() : WeekType.BOTH;
            for (int i = 0; i < remaining; i++) {
                unitsToPlace.add(new PlacementUnit(groupList, wt));
            }
        }

        // Обычные (одиночные) предметы
        for (Subject s : singleSubjects) {
            int totalSlotsNeeded = calcSlotsNeeded(s);
            int already = alreadyPlacedSlots.getOrDefault(s.getId(), 0);
            int remaining = Math.max(0, totalSlotsNeeded - already);
            WeekType wt = s.getPreferredWeekType() != null ? s.getPreferredWeekType() : WeekType.BOTH;
            for (int i = 0; i < remaining; i++) {
                unitsToPlace.add(new PlacementUnit(List.of(s), wt));
            }
        }

        long deadline = System.currentTimeMillis() + 12_000;
        boolean success = backtrack(unitsToPlace, 0, ctx, settings, deadline);
        ctx.addLog("Автосоставление", success
                ? "Расписание успешно сгенерировано (закреплённых пар сохранено: " + alreadyPlacedSlots.values().stream().mapToInt(Integer::intValue).sum() + ")"
                : "Автосоставление завершилось с неразмещёнными парами (проверьте ограничения)");
        return success;
    }

    private int calcSlotsNeeded(Subject s) {
        int weeks = Math.max(1, s.getEndWeek() - s.getStartWeek() + 1);
        WeekType wt = s.getPreferredWeekType() != null ? s.getPreferredWeekType() : WeekType.BOTH;
        int lessonsPerCycle = (wt == WeekType.BOTH) ? weeks : Math.max(1, (weeks + 1) / 2);
        return Math.max(1, (int) Math.ceil((double) s.getTotalLessons() / lessonsPerCycle));
    }

    private boolean backtrack(List<PlacementUnit> units, int idx, ScheduleContext ctx, GlobalSettings settings, long deadline) {
        if (System.currentTimeMillis() > deadline) return false;
        if (idx == units.size()) return true;

        PlacementUnit unit = units.get(idx);
        int maxDays = settings.isSaturdayEnabled() ? 6 : 5;

        for (int day = 1; day <= maxDays; day++) {
            for (int num = 1; num <= settings.getMaxLessonsPerDay(); num++) {
                for (Room room : settings.getRooms()) {
                    List<Lesson> batch = new ArrayList<>();
                    for (Subject s : unit.subjects) {
                        Lesson l = new Lesson(
                                UUID.randomUUID().toString(),
                                s.getId(),
                                room.getId(),
                                day,
                                num,
                                unit.weekType,
                                false
                        );
                        batch.add(l);
                    }

                    ctx.getLessons().addAll(batch);
                    if (validator.validateWithoutWindows(ctx, settings).isEmpty()) {
                        if (backtrack(units, idx + 1, ctx, settings, deadline)) {
                            return true;
                        }
                    }
                    ctx.getLessons().removeAll(batch);
                }
            }
        }
        return false;
    }
}