package com.university.schedule.export;

import com.university.schedule.model.*;
import org.apache.poi.ss.usermodel.*;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;

import java.io.File;
import java.io.FileOutputStream;
import java.util.List;

public class ExcelExporter {
    public void export(ScheduleContext ctx, GlobalSettings settings, File file) throws Exception {
        exportFiltered(ctx, settings, ctx.getLessons(), "Сводное расписание университета", file);
    }

    public void exportFiltered(ScheduleContext ctx, GlobalSettings settings, List<Lesson> lessonsToExport, String title, File file) throws Exception {
        try (Workbook wb = new XSSFWorkbook()) {
            Sheet sheet = wb.createSheet("Расписание");

            Row titleRow = sheet.createRow(0);
            titleRow.createCell(0).setCellValue(title);

            int maxDays = settings.isSaturdayEnabled() ? 6 : 5;
            createHeaderRow(sheet, maxDays);
            fillScheduleRows(sheet, ctx, settings, lessonsToExport, maxDays);

            for (int c = 0; c <= maxDays; c++) {
                sheet.autoSizeColumn(c);
            }
            try (FileOutputStream fos = new FileOutputStream(file)) {
                wb.write(fos);
            }
        }
    }

    private void createHeaderRow(Sheet sheet, int maxDays) {
        String[] days = {"Пара / Время", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
        Row header = sheet.createRow(1);
        for (int c = 0; c <= maxDays; c++) {
            header.createCell(c).setCellValue(days[c]);
        }
    }

    private void fillScheduleRows(Sheet sheet, ScheduleContext ctx, GlobalSettings settings, List<Lesson> lessonsToExport, int maxDays) {
        for (int num = 1; num <= settings.getMaxLessonsPerDay(); num++) {
            Row row = sheet.createRow(num + 1);
            String time = settings.getBellSchedule().getOrDefault(num, "");
            row.createCell(0).setCellValue(num + " пара (" + time + ")");

            for (int day = 1; day <= maxDays; day++) {
                String cellValue = buildCellContent(ctx, settings, lessonsToExport, day, num);
                row.createCell(day).setCellValue(cellValue);
            }
        }
    }

    private String buildCellContent(ScheduleContext ctx, GlobalSettings settings, List<Lesson> lessonsToExport, int day, int num) {
        StringBuilder cellText = new StringBuilder();
        for (Lesson l : lessonsToExport) {
            if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
                cellText.append(formatLessonLine(ctx, settings, l));
            }
        }
        return cellText.toString().trim();
    }

    private String formatLessonLine(ScheduleContext ctx, GlobalSettings settings, Lesson l) {
        Subject subj = ctx.getSubjects().stream()
                .filter(s -> s.getId().equals(l.getSubjectId()))
                .findFirst()
                .orElse(null);

        String subjName = subj != null ? subj.getName() : "Предмет";
        String groupInfo = resolveGroupInfo(ctx, subj);
        String roomNum = settings.getRooms().stream()
                .filter(r -> r.getId().equals(l.getRoomId()))
                .map(Room::getNumber)
                .findFirst()
                .orElse("?");

        String weekTag = formatWeekTag(l.getWeekType());
        return weekTag + subjName + " — " + groupInfo + " (а." + roomNum + ")\n";
    }

    private String resolveGroupInfo(ScheduleContext ctx, Subject subj) {
        if (subj == null) return "";
        StudentGroup grp = ctx.getGroups().stream()
                .filter(g -> g.getId().equals(subj.getGroupId()))
                .findFirst()
                .orElse(null);
        if (grp == null) return "";

        String groupInfo = grp.getName();
        if (subj.getSubgroupId() != null) {
            String sgName = grp.getSubgroups().stream()
                    .filter(sg -> sg.getId().equals(subj.getSubgroupId()))
                    .map(Subgroup::getName)
                    .findFirst()
                    .orElse("");
            if (!sgName.isEmpty()) {
                groupInfo += " [" + sgName + "]";
            }
        }
        return groupInfo;
    }

    private String formatWeekTag(WeekType weekType) {
        if (weekType == WeekType.UPPER) return "[Верх. нед.] ";
        if (weekType == WeekType.LOWER) return "[Нижн. нед.] ";
        return "";
    }
}
