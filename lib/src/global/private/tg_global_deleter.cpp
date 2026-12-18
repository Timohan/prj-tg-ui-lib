/*!
 * \file
 * \brief file tg_global_deleter.cpp
 *
 * global deleter collector
 *
 * Copyright of Timo Hannukkala. All rights reserved.
 *
 * \author Timo Hannukkala <timohannukkala@hotmail.com>
 */

#include "tg_global_deleter.h"
#include "../tg_global_macros.h"
#include "../tg_global_log.h"
#include "../../item2d/tg_menu_top.h"
#include "../../item2d/private/tg_menu_top_private.h"
#include "../../item2d/private/item2d/tg_item2d_menu.h"
#include "../../item2d/private/tg_combo_box_private.h"

TgGlobalDeleter *TgGlobalDeleter::m_globalDeleter = nullptr;

TgGlobalDeleter *TgGlobalDeleter::getInstance()
{
    TG_FUNCTION_BEGIN();
    if (!TgGlobalDeleter::m_globalDeleter) {
        TgGlobalDeleter::m_globalDeleter = new TgGlobalDeleter();
    }
    TG_FUNCTION_END();
    return TgGlobalDeleter::m_globalDeleter;
}

void TgGlobalDeleter::addTopMenu(TgMenuTopPrivate *topItem, TgMenuItem *menuItem)
{
    m_mutex.lock();
    TgDeleterInfo item;
    item.m_type = TgDeleterInfoType::TopMenuItem;
    item.m_itemType.m_topMenuItem.m_topItem = topItem;
    item.m_itemType.m_topMenuItem.m_item = menuItem;
    m_listItemsToDelete.push_back(item);
    m_mutex.unlock();
}

void TgGlobalDeleter::addSubMenu(TgItem2dMenu *parentMenu, TgMenuItem *menuItem)
{
    m_mutex.lock();
    TgDeleterInfo item;
    item.m_type = TgDeleterInfoType::SubMenuItem;
    item.m_itemType.m_subMenuItem.m_subItem = parentMenu;
    item.m_itemType.m_subMenuItem.m_item = menuItem;
    m_listItemsToDelete.push_back(item);
    m_mutex.unlock();
}

void TgGlobalDeleter::addComboBoxMenu(TgComboBoxPrivate *comboBoxMenu, TgMenuItem *menuItem)
{
    m_mutex.lock();
    TgDeleterInfo item;
    item.m_type = TgDeleterInfoType::ComboBoxMenuItem;
    item.m_itemType.m_comboBoxMenuItem.m_comboBoxItem = comboBoxMenu;
    item.m_itemType.m_comboBoxMenuItem.m_item = menuItem;
    m_listItemsToDelete.push_back(item);
    m_mutex.unlock();
}

void TgGlobalDeleter::add(TgItem2d *itemToDelete)
{
    m_mutex.lock();
    TgDeleterInfo item;
    item.m_type = TgDeleterInfoType::NormalItem;
    item.m_itemType.m_normalItem.m_item = itemToDelete;
    m_listItemsToDelete.push_back(item);
    m_mutex.unlock();
}

bool TgGlobalDeleter::removeItems()
{
    // items are taken from the list while m_mutex is locked, and deleted after m_mutex is unlocked:
    // deleteMenu() locks the mutex of combo box/menu, and for example TgComboBoxPrivate::removeItemText()
    // calls addComboBoxMenu() while its own mutex is locked, so deleting while m_mutex is locked
    // could deadlock (lock order deleter -> combo box here, combo box -> deleter there)
    std::vector<TgDeleterInfo> listItemsToDelete;
    m_mutex.lock();
    listItemsToDelete.swap(m_listItemsToDelete);
    m_mutex.unlock();
    bool ret = !listItemsToDelete.empty();
    for (size_t i=0;i<listItemsToDelete.size();i++) {
        switch (listItemsToDelete[i].m_type) {
            case TgDeleterInfoType::NormalItem:
                delete listItemsToDelete[i].m_itemType.m_normalItem.m_item;
                break;
            case TgDeleterInfoType::TopMenuItem:
                listItemsToDelete[i].m_itemType.m_topMenuItem.m_topItem->deleteMenu( listItemsToDelete[i].m_itemType.m_topMenuItem.m_item );
                break;
            case TgDeleterInfoType::SubMenuItem:
                listItemsToDelete[i].m_itemType.m_subMenuItem.m_subItem->deleteMenu( listItemsToDelete[i].m_itemType.m_subMenuItem.m_item );
                break;
            case TgDeleterInfoType::ComboBoxMenuItem:
                listItemsToDelete[i].m_itemType.m_comboBoxMenuItem.m_comboBoxItem->deleteMenu( listItemsToDelete[i].m_itemType.m_comboBoxMenuItem.m_item );
                break;
            default:
                break;
        }
    }
    return ret;
}
