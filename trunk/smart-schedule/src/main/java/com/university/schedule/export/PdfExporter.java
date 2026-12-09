package com.university.schedule.export;

import com.lowagie.text.*;
import com.lowagie.text.pdf.*;
import com.university.schedule.model.*;

import java.io.File;
import java.io.FileOutputStream;
import java.util.List;

public class PdfExporter {
    public void export(ScheduleContext ctx, GlobalSettings settings, File file) throws Exception {
        exportFiltered(ctx, settings, ctx.getLessons(), "Сводное расписание университета", file);
    }

    public void exportFiltered(ScheduleContext ctx, GlobalSettings settings, List<Lesson> lessonsToExport, String title, File file) throws Exception {
        Document doc = new Document(PageSize.A4.rotate());
        PdfWriter.getInstance(doc, new FileOutputStream(file));
        doc.open();

        BaseFont bf = loadCyrillicFont();
        Font titleFont = new Font(bf, 14, Font.BOLD);
        Font cellFont = new Font(bf, 9, Font.NORMAL);

        doc.add(new Paragraph(title + "\n\n", titleFont));

        int maxDays = settings.isSaturdayEnabled() ? 6 : 5;
        PdfPTable table = new PdfPTable(maxDays + 1);
        table.setWidthPercentage(100);

        addHeaderRow(table, maxDays, cellFont);
        fillScheduleRows(table, ctx, settings, lessonsToExport, maxDays, cellFont);

        doc.add(table);
        doc.close();
    }

    private void addHeaderRow(PdfPTable table, int maxDays, Font cellFont) {
        String[] days = {"Пара", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
        for (int c = 0; c <= maxDays; c++) {
            table.addCell(new PdfPCell(new Phrase(days[c], cellFont)));
        }
    }

    private void fillScheduleRows(PdfPTable table, ScheduleContext ctx, GlobalSettings settings,
                                  List<Lesson> lessonsToExport, int maxDays, Font cellFont) {
        for (int num = 1; num <= settings.getMaxLessonsPerDay(); num++) {
            String time = settings.getBellSchedule().getOrDefault(num, "");
            table.addCell(new PdfPCell(new Phrase(num + " пара\n" + time, cellFont)));

            for (int day = 1; day <= maxDays; day++) {
                String cellContent = buildCellContent(ctx, settings, lessonsToExport, day, num);
                table.addCell(new PdfPCell(new Phrase(cellContent, cellFont)));
            }
        }
    }

    private String buildCellContent(ScheduleContext ctx, GlobalSettings settings,
                                    List<Lesson> lessonsToExport, int day, int num) {
        StringBuilder sb = new StringBuilder();
        for (Lesson l : lessonsToExport) {
            if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
                sb.append(formatLessonLine(ctx, settings, l));
            }
        }
        return sb.toString().trim();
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
        return weekTag + subjName + " (" + groupInfo + ", а." + roomNum + ")\n";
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
        if (weekType == WeekType.UPPER) return "[Верх] ";
        if (weekType == WeekType.LOWER) return "[Низ] ";
        return "";
    }

    private BaseFont loadCyrillicFont() throws Exception {
        String[] candidates = {
                "C:\\Windows\\Fonts\\arial.ttf",
                "/System/Library/Fonts/Supplemental/Arial.ttf",
                "/Library/Fonts/Arial.ttf",
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
        };
        for (String path : candidates) {
            if (new File(path).exists()) {
                return BaseFont.createFont(path, BaseFont.IDENTITY_H, BaseFont.EMBEDDED);
            }
        }
        return BaseFont.createFont(BaseFont.HELVETICA, BaseFont.CP1252, BaseFont.NOT_EMBEDDED);
    }
}
