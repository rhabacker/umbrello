/*
    SPDX-FileCopyrightText: 2015 Ralf Habacker <ralf.habacker@freenet.de>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "testmessagewidget.h"

#include "messagewidget.h"
#include "objectwidget.h"
#include "umlfolder.h"
#include "umlscene.h"
#include "umlview.h"

#include <QGraphicsSceneMouseEvent>

class TestableMessageWidget : public MessageWidget
{
public:
    using MessageWidget::MessageWidget;

    bool inResizeArea(QGraphicsSceneMouseEvent *event)
    {
        return isInResizeArea(event);
    }
};

void TestMessageWidget::test_selfMessageResizeArea()
{
    UMLFolder folder(QStringLiteral("testfolder"));
    UMLView view(&folder);
    UMLScene *scene = view.umlScene();

    UMLObject object(nullptr);
    ObjectWidget objectWidget(scene, &object);
    scene->addWidgetCmd(&objectWidget);

    // A self-message has identical X coordinates at both ends.
    TestableMessageWidget message(scene, &objectWidget, 100, 100,
                                  Uml::SequenceMessage::Synchronous);
    scene->addWidgetCmd(&message);

    QGraphicsSceneMouseEvent event(QEvent::GraphicsSceneMouseMove);

    // The bottom-right corner must be inside the resize area.
    event.setScenePos(QPointF(message.x() + message.width() - 1,
                              message.y() + message.height() - 1));
    QVERIFY(message.inResizeArea(&event));

    // A point above the bottom resize strip must not match.
    event.setScenePos(QPointF(message.x() + message.width() - 1,
                              message.y() + message.height() - 10));
    QVERIFY(!message.inResizeArea(&event));
}

void TestMessageWidget::test_nestedActivationStacking()
{
    UMLFolder folder(QStringLiteral("testfolder"));
    UMLView view(&folder);
    UMLScene *scene = view.umlScene();
    scene->setType(Uml::DiagramType::Sequence);

    UMLObject caller(nullptr);
    UMLObject receiver(nullptr);
    ObjectWidget callerWidget(scene, &caller);
    ObjectWidget receiverWidget(scene, &receiver);
    receiverWidget.setX(200);
    scene->addWidgetCmd(&callerWidget);
    scene->addWidgetCmd(&receiverWidget);

    const auto synchronous = Uml::SequenceMessage::Synchronous;
    TestableMessageWidget inner(scene, &receiverWidget, &receiverWidget, 240, synchronous);
    TestableMessageWidget middle(scene, &receiverWidget, &receiverWidget, 200, synchronous);
    TestableMessageWidget outer(scene, &callerWidget, &receiverWidget, 150, synchronous);
    scene->addWidgetCmd(&inner);
    scene->addWidgetCmd(&middle);
    scene->addWidgetCmd(&outer);

    // Resizing makes earlier calls enclose calls that were added first.
    outer.setSize(outer.width(), 160);
    middle.setSize(middle.width(), 80);
    QVERIFY(inner.zValue() > middle.zValue());
    QVERIFY(middle.zValue() > outer.zValue());

    const auto click = [scene](const QPointF& point) {
        QGraphicsSceneMouseEvent press(QEvent::GraphicsSceneMousePress);
        press.setButton(Qt::LeftButton);
        press.setButtons(Qt::LeftButton);
        press.setScenePos(point);
        QCoreApplication::sendEvent(scene, &press);

        QGraphicsSceneMouseEvent release(QEvent::GraphicsSceneMouseRelease);
        release.setButton(Qt::LeftButton);
        release.setScenePos(point);
        QCoreApplication::sendEvent(scene, &release);
    };

    click(QPointF(outer.x() + outer.width() / 2, outer.y() + 30));
    QVERIFY(outer.isSelected());
    QVERIFY(middle.zValue() > outer.zValue());

    click(QPointF(middle.x() + middle.width() / 2, middle.y() + 4));
    QVERIFY(middle.isSelected());
    QVERIFY(inner.zValue() > middle.zValue());
}

QTEST_MAIN(TestMessageWidget)
