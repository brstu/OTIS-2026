package com.university.schedule.model;

public class Conflict {
    private String lessonId;
    private String message;

    public Conflict() {}

    public Conflict(String lessonId, String message) {
        this.lessonId = lessonId;
        this.message = message;
    }

    public String getLessonId() { return lessonId; }
    public void setLessonId(String lessonId) { this.lessonId = lessonId; }
    public String getMessage() { return message; }
    public void setMessage(String message) { this.message = message; }
}
