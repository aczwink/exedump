/*
 * Copyright (c) 2025 Amir Czwink (amir130@hotmail.de)
 *
 * This file is part of exedump.
 *
 * exedump is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * exedump is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with exedump.  If not, see <http://www.gnu.org/licenses/>.
 */
//Class header
#include "ResourcesTable.hpp"

//Source: https://learn.microsoft.com/en-us/windows/win32/debug/pe-format#the-rsrc-section

//Private methods
void ResourcesTable::ReadDataEntry(const TreePath& parent, SeekableInputStream &inputStream)
{
	DataReader dataReader(false, inputStream);

	uint32 dataRVA = dataReader.ReadUInt32() - this->baseAddress;
	uint32 size = dataReader.ReadUInt32();
	dataReader.ReadUInt32(); //code page, typically 0
	ASSERT_EQUALS(0, dataReader.ReadUInt32()); //Reserved

	inputStream.SeekTo(dataRVA);
	LimitedInputStream limitedInputStream(inputStream, size);

	switch(parent.type)
	{
		case 6: //RT_STRING
			this->ReadStringTable(parent.id, limitedInputStream);
			break;
	}
}

void ResourcesTable::ReadStringTable(uint32 baseStringId, InputStream &inputStream)
{
	//Source: https://pefile.readthedocs.io/en/latest/usage/ReadingResourceStrings.html

	DataReader dataReader(false, inputStream);
	TextReader textReader(inputStream, TextCodecType::UTF16_LE);

	for(uint8 i = 0; i < 16; i++)
	{
		uint16 length = dataReader.ReadUInt16();
		String s = textReader.ReadString(length);
		uint32 stringId = (baseStringId - 1) * 16 + i;

		if(length > 0)
			this->stringTable[stringId] = s;
	}
}

void ResourcesTable::ReadTable(const TreePath& parent, SeekableInputStream& inputStream)
{
	DataReader dataReader(false, inputStream);

	ASSERT_EQUALS(0, dataReader.ReadUInt32()); //Characteristics
	dataReader.ReadUInt32(); //Time/Date Stamp
	dataReader.ReadUInt16(); //Major Version
	dataReader.ReadUInt16(); //Minor Version

	uint16 nameEntriesCount = dataReader.ReadUInt16();
	uint16 idEntriesCount = dataReader.ReadUInt16();

	for(uint32 i = 0; i < (nameEntriesCount + idEntriesCount); i++)
	{
		uint32 name = dataReader.ReadUInt32();
		uint32 offset = dataReader.ReadUInt32();

		uint64 currentOffset = inputStream.QueryCurrentOffset();
		if(name & 0x80000000)
		{
			inputStream.SeekTo(name & 0x7FFFFFFF);
			uint16 size = dataReader.ReadUInt16();

			TextReader textReader(inputStream, TextCodecType::UTF16_LE);
			textReader.ReadStringBySize(size); //id
		}

		TreePath child = parent;
		child.level++;
		this->SetIdInTreePath(name, child);

		inputStream.SeekTo(offset & 0x7FFFFFFF);

		if(offset & 0x80000000)
			this->ReadTable(child, inputStream);
		else
			this->ReadDataEntry(child, inputStream);

		inputStream.SeekTo(currentOffset);
	}
}

void ResourcesTable::SetIdInTreePath(uint32 id, ResourcesTable::TreePath& treePath) const
{
	switch(treePath.level)
	{
		case 0:
			treePath.type = id;
			break;
		case 1:
			treePath.id = id;
			break;
		case 2:
			treePath.lang = id;
			break;
	}
}
